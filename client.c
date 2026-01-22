#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define SERVER_PORT 8080
#define SERVER_IP "127.0.0.1"
#define BUFFER_SIZE 4096
#define NUM_CLIENTS 5

void *client_thread(void *arg) {
    int id = *(int *)arg;

    int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0)
        return NULL;

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    server_addr.sin_addr.s_addr = inet_addr(SERVER_IP);

    if (connect(sock_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        close(sock_fd);
        return NULL;
    }

    char msg[64];
    snprintf(msg, sizeof(msg), "hello from client %d\n", id);

    send(sock_fd, msg, strlen(msg), 0);

    char buffer[BUFFER_SIZE];
    ssize_t n = recv(sock_fd, buffer, sizeof(buffer) - 1, 0);
    if (n > 0) {
        buffer[n] = '\0';
        printf("client %d received: %s", id, buffer);
    }

    close(sock_fd);
    return NULL;
}

int main(void) {
    pthread_t threads[NUM_CLIENTS];
    int ids[NUM_CLIENTS];

    for (int i = 0; i < NUM_CLIENTS; i++) {
        ids[i] = i + 1;
        pthread_create(&threads[i], NULL, client_thread, &ids[i]);
    }

    for (int i = 0; i < NUM_CLIENTS; i++) {
        pthread_join(threads[i], NULL);
    }

    return 0;
}
