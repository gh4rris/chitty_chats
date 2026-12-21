#include "net.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/poll.h>
#include <sys/types.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <poll.h>
#include <errno.h>


void remove_fd(struct pollfd *fds, nfds_t *nfds, nfds_t i) {
    close(fds[i].fd);
    fds[i] = fds[*nfds - 1];
    (*nfds)--;
}

int connect_client(int socket_fd, nfds_t *nfds) {
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);

    int client_fd = accept(socket_fd, (struct sockaddr *)&client_addr, &client_len);
    if (client_fd == -1) {
        perror("accept");
    } else if (*nfds == MAX_FDS) {
        fprintf(stderr, "Too many clients, rejecting connection\n");
        close(client_fd);
    } else {
        char ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, ip, sizeof(ip));
        printf("Client connected from %s:%d (fd %d)\n", ip, ntohs(client_addr.sin_port), client_fd);
    }
    return client_fd;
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

    struct pollfd fds[MAX_FDS];
    nfds_t nfds = 0;

    fds[nfds++] = (struct pollfd){ .fd = socket_fd, .events = POLLIN };

    for (;;) {
        if (poll(fds, nfds, -1) == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("poll");
            break;
        }

        if (fds[0].revents & POLLIN) {
            int client_fd = connect_client(socket_fd, &nfds);
            fds[nfds++] = (struct pollfd){ .fd = client_fd, .events = POLLIN };
        }

        for (nfds_t i = 1; i < nfds; ) {
            if (fds[i].revents & (POLLIN | POLLERR | POLLHUP)) {
                char buffer[BUFFER_SIZE];
                ssize_t n = recv(fds[i].fd, buffer, sizeof(buffer), 0);

                if (n <= 0) {
                    if (n == -1) {
                        perror("receive");
                    }
                    printf("Client fd %d disconnected\n", fds[i].fd);
                    remove_fd(fds, &nfds, i);
                    continue;
                }

                printf("[fd %d] %zd bytes: %.*s", fds[i].fd, n, (int)n, buffer);

                if (send_all(fds[i].fd, buffer, (size_t)n) == -1) {
                    perror("send");
                    remove_fd(fds, &nfds, i);
                    continue;
                }
            }
            i++;
        }
    }

}
