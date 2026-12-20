#include "net.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>


int main() {
    int socket_fd = socket(AF_INET, SOL_SOCKET, 0);
    if (socket_fd == -1) {
        perror("socket");
        return EXIT_FAILURE;
    }

    struct sockaddr_in server_addr = {
        .sin_family = AF_INET,
        .sin_port = htons(PORT)
    };
    if (inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr) != 1) {
        fprintf(stderr, "Invalid address: %s\n", SERVER_IP);
        close(socket_fd);
        return EXIT_FAILURE;
    }

    if (connect(socket_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        perror("connect");
        close(socket_fd);
        return EXIT_FAILURE;
    }

    printf("Connected to %s:%d\n", SERVER_IP, PORT);
    printf("Send a message:\n");

    char line[BUFFER_SIZE];
    char buffer[BUFFER_SIZE];

    while (fgets(line, sizeof(line), stdin) != nullptr) {
        if (send_all(socket_fd, line, strlen(line)) == -1) {
            perror("send");
            break;
        }
        ssize_t n = recv(socket_fd, buffer, sizeof(buffer), 0);
        if (n == -1) {
            perror("receive");
            break;
        }
        if (n == 0) {
            printf("Server closed the connection\n");
            break;
        }

        printf("Echo: %.*s", (int)n, buffer);
    }

    close(socket_fd);
    return 0;
}
