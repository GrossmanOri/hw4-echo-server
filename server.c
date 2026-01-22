#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define SERVER_PORT 8080
#define BUFFER_SIZE 4096
#define BACKLOG 10

/* counts how many clients are connected at the same time */
int active_clients = 0;

/* protects access to active_clients */
pthread_mutex_t clients_mutex = PTHREAD_MUTEX_INITIALIZER;

/* sends all bytes even if send() sends only part of them */
ssize_t send_all(int fd, const void *buf, size_t len) {
    size_t sent = 0;
    const char *p = buf;

    while (sent < len) {
        ssize_t n = send(fd, p + sent, len - sent, 0);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        sent += n;
    }
    return sent;
}

void *client_handler(void *arg) {
    int client_fd = *(int *)arg;
    free(arg);

    pthread_detach(pthread_self());

    pthread_mutex_lock(&clients_mutex);
    active_clients++;
    printf("client connected, active clients: %d\n", active_clients);
    pthread_mutex_unlock(&clients_mutex);

    char buffer[BUFFER_SIZE];

    while (1) {
        ssize_t n = recv(client_fd, buffer, sizeof(buffer), 0);
        if (n <= 0)
            break;

        /* convert lowercase letters to uppercase */
        for (ssize_t i = 0; i < n; i++) {
            if (buffer[i] >= 'a' && buffer[i] <= 'z')
                buffer[i] = buffer[i] - ('a' - 'A');
        }

        if (send_all(client_fd, buffer, n) < 0)
            break;
    }

    close(client_fd);

    pthread_mutex_lock(&clients_mutex);
    active_clients--;
    printf("client disconnected, active clients: %d\n", active_clients);
    pthread_mutex_unlock(&clients_mutex);

    return NULL;
}

int main(void) {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        exit(1);
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        exit(1);
    }

    if (listen(server_fd, BACKLOG) < 0) {
        perror("listen");
        exit(1);
    }

    printf("server listening on port %d\n", SERVER_PORT);

    while (1) {
        int client_fd = accept(server_fd, NULL, NULL);
        if (client_fd < 0)
            continue;

        int *fd_ptr = malloc(sizeof(int));
        if (!fd_ptr) {
            close(client_fd);
            continue;
        }

        *fd_ptr = client_fd;

        pthread_t tid;
        pthread_create(&tid, NULL, client_handler, fd_ptr);
    }

    return 0;
}
