CC = clang
CFLAGS = -std=c23 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined -fno-sanitize-recover=all

chitty_chats: server.c client.c config.h
	$(CC) $(CFLAGS) -o server server.c
	$(CC) $(CFLAGS) -o client client.c

