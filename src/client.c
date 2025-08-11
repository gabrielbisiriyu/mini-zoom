#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h> 
#include <pthread.h>
#include <arpa/inet.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <signal.h>
#include "common.h"

//#define BUFFER_SIZE 1024

int sockfd;
char username[50];
pid_t voice_pid = -1;  // Track voice_udp process

void *receive_handler(void *arg) {
    char buffer[BUFFER_SIZE];
    while (1) {
        memset(buffer, 0, BUFFER_SIZE);
        int n = recv(sockfd, buffer, BUFFER_SIZE, 0);
        if (n <= 0) break;

        // File receiving
        if (strncmp(buffer, "/file", 5) == 0) {
            char filename[256];
            recv(sockfd, filename, sizeof(filename), 0);

            long filesize;
            recv(sockfd, &filesize, sizeof(filesize), 0);

            mkdir("downloads", 0777);
            char filepath[300];
            snprintf(filepath, sizeof(filepath), "downloads/%s", filename);

            FILE *fp = fopen(filepath, "wb");
            if (!fp) {
                perror("Cannot write file");
                continue;
            }

            long received = 0;
            while (received < filesize) {
                int len = recv(sockfd, buffer, BUFFER_SIZE, 0);
                if (len <= 0) break;
                fwrite(buffer, 1, len, fp);
                received += len;
            }
            fclose(fp);
            char abs_path[512];
            realpath(filepath, abs_path);  // Convert to full absolute path
            printf("📥 File downloaded: %s (%ld bytes)\n", abs_path, filesize);
            continue;
        }

        printf("%s\n", buffer);
        fflush(stdout);

        if (strncmp(buffer, "/incoming", 9) == 0) {
            char caller[50];
            sscanf(buffer, "/incoming %s", caller);
            printf("📞 Incoming call from %s. Type /accept %s or /reject %s\n", caller, caller, caller);
        }

        if (strncmp(buffer, "/peer", 5) == 0) {
            char ip[50];
            int port;
            sscanf(buffer, "/peer %s %d", ip, &port);

            printf("🎤 Setting up voice call with %s:%d...\n", ip, port);
            sleep(1);

            voice_pid = fork();
            if (voice_pid == 0) {
                char port_str[10];
                snprintf(port_str, sizeof(port_str), "%d", port);
                execl("./build/voice_udp", "./build/voice_udp", ip, port_str, NULL);
                perror("❌ execl failed");
                exit(1);
            } else if (voice_pid > 0) {
                printf("✅ voice_udp launched (PID %d). Type /hangup to end the call.\n", voice_pid);
            } else {
                perror("❌ fork failed");
            }
        }
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <server_ip> <server_port>\n", argv[0]);
        exit(1);
    }

    char *server_ip = argv[1];
    int server_port = atoi(argv[2]);

    printf("Enter your username: ");
    fgets(username, sizeof(username), stdin);
    username[strcspn(username, "\n")] = '\0';

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(server_port);
    inet_pton(AF_INET, server_ip, &server_addr.sin_addr);

    if (connect(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("❌ Connection failed");
        exit(1);
    }

    send(sockfd, username, strlen(username), 0);

    printf("\n✅ Connected as [%s]\n", username);
    printf("📨 Type messages to chat\n");
    printf("📁 Use /sendfile <filename> to share a file\n");
    printf("📞 Use /call <user> to start a voice call\n");
    printf("✅ Use /accept <user> to accept a call\n");
    printf("🚫 Use /reject <user> to reject a call\n");
    printf("🔚 Use /hangup to end a voice call\n\n");

    pthread_t recv_thread;
    pthread_create(&recv_thread, NULL, receive_handler, NULL);

    char msg[BUFFER_SIZE];
    while (1) {
        fgets(msg, BUFFER_SIZE, stdin);
        msg[strcspn(msg, "\n")] = '\0';

        if (strncmp(msg, "/hangup", 7) == 0) {
            if (voice_pid > 0) {
                kill(voice_pid, SIGTERM);
                waitpid(voice_pid, NULL, 0);
                printf("📴 Call ended.\n");
                voice_pid = -1;
            } else {
                printf("⚠️ No active call to hang up.\n");
            }
            continue;
        }

        if (strncmp(msg, "/sendfile ", 10) == 0) {
            char filename[256];
            if (sscanf(msg + 10, "%255s", filename) != 1) {
                printf("⚠️ Invalid filename.\n");
                continue;
            }

            FILE *fp = fopen(filename, "rb");
            if (!fp) {
                perror("File open failed");
                continue;
            }

            fseek(fp, 0, SEEK_END);
            long filesize = ftell(fp);
            fseek(fp, 0, SEEK_SET);

            send(sockfd, "/file", 5, 0);
            usleep(10000);
            send(sockfd, filename, sizeof(filename), 0);
            usleep(10000);
            send(sockfd, &filesize, sizeof(filesize), 0);

            char filebuf[BUFFER_SIZE];
            int n;
            while ((n = fread(filebuf, 1, BUFFER_SIZE, fp)) > 0) {
                send(sockfd, filebuf, n, 0);
            }
            fclose(fp);
            printf("✅ File '%s' sent (%ld bytes)\n", filename, filesize);
            continue;
        }

        char message_with_newline[BUFFER_SIZE + 2];
        snprintf(message_with_newline, sizeof(message_with_newline), "%s\n", msg);
        send(sockfd, message_with_newline, strlen(message_with_newline), 0);
    }

    close(sockfd);
    return 0;
}
