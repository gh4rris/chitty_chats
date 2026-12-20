#include "net.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <signal.h>
#include <netinet/in.h>
#include <arpa/inet.h>


void handle_client(int client_fd) {
    char buffer[BUFFER_SIZE];

    for (;;) {
        ssize_t n = recv(client_fd, buffer, sizeof(buffer), 0);
        if (n == -1) {
            perror("receive");
            break;
        }
        if (n == 0) {
            printf("Client disconnected\n");
            break;
        }
        printf("[%d] Received %zd bytes: %.*s", (int)getpid(), n, (int)n, buffer);

        if (send_all(client_fd, buffer, (size_t)n) == -1) {
            perror("send");
            break;
        }
    }
}

int open_listener(int *opt, size_t opt_size) {
    int socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd == -1) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    if (setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR, opt, opt_size) == -1) {
        perror("setsocketopt");
        close(socket_fd);
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_addr.s_addr = htonl(INADDR_ANY),
        .sin_port = htons(PORT)
    };
    if (bind(socket_fd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        perror("bind");
        close(socket_fd);
        exit(EXIT_FAILURE);
    }

    if (listen(socket_fd, BACKLOG) == -1) {
        perror("listen");
        close(socket_fd);
        exit(EXIT_FAILURE);
    }
    printf("Listening on port %d...\n", PORT);
    return socket_fd;
}

int main() {
    int opt = 1;
    int socket_fd = open_listener(&opt, sizeof(opt));

    signal(SIGCHLD, SIG_IGN);
    for (;;) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);

        int client_fd = accept(socket_fd, (struct sockaddr *)&client_addr, &client_len);
        if (client_fd == -1) {
            perror("accept");
            continue;
        }

        char ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, ip, sizeof(ip));
        printf("Client connected from %s:%d\n", ip, ntohs(client_addr.sin_port));

        pid_t pid = fork();
        if (pid == -1) {
            perror("fork");
            close(client_fd);
            continue;
        }

        if (pid == 0) {
            close(socket_fd);
            handle_client(client_fd);
            close(client_fd);
            exit(EXIT_SUCCESS);
        }

        close(client_fd);
    }

}
