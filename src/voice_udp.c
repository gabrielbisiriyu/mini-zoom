#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>

#define AUDIO_PORT 50000
#define PACKET_SIZE 1024

int sockfd;
struct sockaddr_in peer_addr;

void *capture_and_send(void *arg) {
    FILE *mic = popen("arecord -f U8 -r 8000 -c 1", "r");
    if (!mic) {
        perror("Failed to open microphone");
        return NULL;
    }

    char buffer[PACKET_SIZE];
    while (fread(buffer, 1, PACKET_SIZE, mic) > 0) {
        sendto(sockfd, buffer, PACKET_SIZE, 0, (struct sockaddr *)&peer_addr, sizeof(peer_addr));
    }

    pclose(mic);
    return NULL;
}

void *receive_and_play(void *arg) {
    FILE *speaker = popen("aplay -f U8 -r 8000 -c 1", "w");
    if (!speaker) {
        perror("Failed to open speaker");
        return NULL;
    }

    char buffer[PACKET_SIZE];
    struct sockaddr_in src_addr;
    socklen_t addr_len = sizeof(src_addr);

    while (1) {
        int len = recvfrom(sockfd, buffer, PACKET_SIZE, 0, (struct sockaddr *)&src_addr, &addr_len);
        if (len > 0) {
            fwrite(buffer, 1, len, speaker);
            fflush(speaker);
        }
    }

    pclose(speaker);
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <peer_ip> <peer_port>\n", argv[0]);
        return 1;
    }

    const char *peer_ip = argv[1];
    int peer_port = atoi(argv[2]);

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    memset(&peer_addr, 0, sizeof(peer_addr));
    peer_addr.sin_family = AF_INET;
    peer_addr.sin_port = htons(peer_port);
    inet_pton(AF_INET, peer_ip, &peer_addr.sin_addr);

    // Bind locally to AUDIO_PORT
    struct sockaddr_in local_addr = {0};
    local_addr.sin_family = AF_INET;
    local_addr.sin_port = htons(AUDIO_PORT);
    local_addr.sin_addr.s_addr = INADDR_ANY;
    bind(sockfd, (struct sockaddr *)&local_addr, sizeof(local_addr));

    pthread_t t1, t2;
    pthread_create(&t1, NULL, capture_and_send, NULL);
    pthread_create(&t2, NULL, receive_and_play, NULL);

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    close(sockfd);
    return 0;
}
