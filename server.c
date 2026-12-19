#include "config.h"

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>


int main() {
    int socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd == -1) {
        perror("socket");
        return EXIT_FAILURE;
    }

    int opt = 1;
    if (setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
        perror("setsocketopt");
        close(socket_fd);
        return EXIT_FAILURE;
    }

    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_addr.s_addr = htonl(INADDR_ANY),
        .sin_port = htons(PORT)
    };
    if (bind(socket_fd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        perror("bind");
        close(socket_fd);
        return EXIT_FAILURE;
    }

    if (listen(socket_fd, BACKLOG) == -1) {
        perror("listen");
        close(socket_fd);
        return EXIT_FAILURE;
    }
    printf("Listening on port %d...\n", PORT);

    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);

    int client_fd = accept(socket_fd, (struct sockaddr *)&client_addr, &client_len);
    if (client_fd == -1) {
        perror("accept");
        close(socket_fd);
        return EXIT_FAILURE;
    }

    char ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &client_addr.sin_addr, ip, sizeof(ip));
    printf("Client connected from %s:%d\n", ip, ntohs(client_addr.sin_port));

    char buffer[BUFFER_SIZE];

    ssize_t n = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
    if (n == -1) {
        perror("receive");
        close(client_fd);
        close(socket_fd);
        return EXIT_FAILURE;
    }

    if (n == 0) {
        printf("Client closed the connection without sending anything\n");
    } else {
        buffer[n] = '\0';
        printf("Received %zd bytes: %s\n", n, buffer);

        const char *reply = "Hello from the server";
        if (send(client_fd, reply, strlen(reply), 0) == -1) {
            perror("send");
        }
    }

    close(client_fd);
    close(socket_fd);
    return 0;
}
