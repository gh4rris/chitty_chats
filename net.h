#pragma once

#include <stddef.h>


constexpr unsigned short PORT = 8080;
constexpr char SERVER_IP[] = "127.0.0.1";
constexpr int BACKLOG = 5;
constexpr size_t BUFFER_SIZE = 1024;
constexpr size_t MAX_FDS = 11;

int send_all(int fd, const char *data, size_t len);
