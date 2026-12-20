CC = clang
CFLAGS = -std=c23 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined -fno-sanitize-recover=all

all: server client

server: server.c net.c net.h
	$(CC) $(CFLAGS) -o server server.c net.c

client: client.c net.c net.h
	$(CC) $(CFLAGS) -o client client.c net.c

clean:
	rm -f server client

