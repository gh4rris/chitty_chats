#include "net.h"

#include <sys/socket.h>
#include <sys/types.h>


int send_all(int fd, const char *data, size_t len) {
    size_t sent = 0;
    while (sent < len) {
        ssize_t n = send(fd, data + sent, len - sent, MSG_NOSIGNAL);
        if (n == -1) {
            return -1;
        }
        sent += n;
    }
    return 0;
}
