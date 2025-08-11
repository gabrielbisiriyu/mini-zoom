#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>
#include "common.h"

//#define MAX_CLIENTS 10
//#define BUFFER_SIZE 1024
//#define AUDIO_PORT 50000

struct client {
    int sockfd;
    struct sockaddr_in addr;
    char username[50];
};

struct client *clients[MAX_CLIENTS];
int client_count = 0;
pthread_mutex_t clients_mutex = PTHREAD_MUTEX_INITIALIZER;

void broadcast(const char *msg, int sender_sockfd) {
    pthread_mutex_lock(&clients_mutex);
    for (int i = 0; i < client_count; ++i) {
        if (clients[i]->sockfd != sender_sockfd) {
            send(clients[i]->sockfd, msg, strlen(msg), 0);
        }
    }
    pthread_mutex_unlock(&clients_mutex);
}

void broadcast_file(const char *filename, long filesize, const char *filedata, int sender_sockfd) {
    pthread_mutex_lock(&clients_mutex);
    for (int i = 0; i < client_count; ++i) {
        if (clients[i]->sockfd != sender_sockfd) {
            send(clients[i]->sockfd, "/file", 5, 0);
            usleep(10000);
            send(clients[i]->sockfd, filename, strlen(filename), 0);
            usleep(10000);
            send(clients[i]->sockfd, &filesize, sizeof(filesize), 0);
            usleep(10000);
            send(clients[i]->sockfd, filedata, filesize, 0);
        }
    }
    pthread_mutex_unlock(&clients_mutex);
}

int find_client_by_username(const char *username) {
    for (int i = 0; i < client_count; ++i) {
        if (strcmp(clients[i]->username, username) == 0) {
            return i;
        }
    }
    return -1;
}

void *handle_client(void *arg) {
    struct client *client = (struct client *)arg;
    char buffer[BUFFER_SIZE];

    recv(client->sockfd, client->username, sizeof(client->username), 0);
    printf("✅ %s connected from %s:%d\n", client->username,
           inet_ntoa(client->addr.sin_addr), ntohs(client->addr.sin_port));

    while (1) {
        memset(buffer, 0, BUFFER_SIZE);
        int bytes = recv(client->sockfd, buffer, BUFFER_SIZE, 0);
        if (bytes <= 0) break;

        if (strncmp(buffer, "/file", 5) == 0) {
            char filename[256];
            long filesize;
            recv(client->sockfd, filename, sizeof(filename), 0);
            recv(client->sockfd, &filesize, sizeof(filesize), 0);

            char *filedata = malloc(filesize);
            long received = 0;
            while (received < filesize) {
                int len = recv(client->sockfd, filedata + received, filesize - received, 0);
                if (len <= 0) break;
                received += len;
            }

            printf("📤 %s sent file '%s' (%ld bytes)\n", client->username, filename, filesize);
            broadcast_file(filename, filesize, filedata, client->sockfd);
            free(filedata);
            continue;
        }

        if (strncmp(buffer, "/call", 5) == 0) {
            char target[50];
            sscanf(buffer, "/call %s", target);
            int idx = find_client_by_username(target);
            if (idx != -1) {
                char notify[BUFFER_SIZE];
                snprintf(notify, sizeof(notify), "/incoming %s", client->username);
                send(clients[idx]->sockfd, notify, strlen(notify), 0);
                snprintf(buffer, sizeof(buffer), "Calling %s...", target);
                send(client->sockfd, buffer, strlen(buffer), 0);
            } else {
                snprintf(buffer, sizeof(buffer), "User %s not found", target);
                send(client->sockfd, buffer, strlen(buffer), 0);
            }
        } else if (strncmp(buffer, "/accept", 7) == 0) {
            char caller[50];
            sscanf(buffer, "/accept %s", caller);
            int idx = find_client_by_username(caller);
            if (idx != -1) {
                struct sockaddr_in peer_addr = client->addr;
                char ip[INET_ADDRSTRLEN];
                inet_ntop(AF_INET, &peer_addr.sin_addr, ip, INET_ADDRSTRLEN);
                snprintf(buffer, sizeof(buffer), "/peer %s %d", ip, AUDIO_PORT);
                send(clients[idx]->sockfd, buffer, strlen(buffer), 0);
                snprintf(buffer, sizeof(buffer), "You accepted call from %s", caller);
                send(client->sockfd, buffer, strlen(buffer), 0);
            }
        } else if (strncmp(buffer, "/reject", 7) == 0) {
            char caller[50];
            sscanf(buffer, "/reject %s", caller);
            int idx = find_client_by_username(caller);
            if (idx != -1) {
                snprintf(buffer, sizeof(buffer), "Call rejected by %s", client->username);
                send(clients[idx]->sockfd, buffer, strlen(buffer), 0);
            }
        } else {
            char msg[BUFFER_SIZE * 2];
            snprintf(msg, sizeof(msg), "%s: %s", client->username, buffer);
            broadcast(msg, client->sockfd);
        }
    }

    printf("❌ Disconnected: %s\n", client->username);
    close(client->sockfd);

    pthread_mutex_lock(&clients_mutex);
    for (int i = 0; i < client_count; ++i) {
        if (clients[i]->sockfd == client->sockfd) {
            free(clients[i]);
            for (int j = i; j < client_count - 1; ++j) {
                clients[j] = clients[j + 1];
            }
            client_count--;
            break;
        }
    }
    pthread_mutex_unlock(&clients_mutex);

    return NULL;
}

int main() {
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(41792);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    bind(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr));
    listen(sockfd, 10);
    printf("🟢 Server listening on port 41792...\n");

    while (1) {
        struct sockaddr_in client_addr;
        socklen_t len = sizeof(client_addr);
        int client_sock = accept(sockfd, (struct sockaddr *)&client_addr, &len);

        pthread_mutex_lock(&clients_mutex);
        if (client_count < MAX_CLIENTS) {
            struct client *new_client = malloc(sizeof(struct client));
            new_client->sockfd = client_sock;
            new_client->addr = client_addr;
            clients[client_count++] = new_client;

            pthread_t tid;
            pthread_create(&tid, NULL, handle_client, new_client);
            pthread_detach(tid);
        } else {
            printf("Max clients reached. Rejecting connection.\n");
            close(client_sock);
        }
        pthread_mutex_unlock(&clients_mutex);
    }

    return 0;
}
