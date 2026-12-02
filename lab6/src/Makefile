
CC = gcc
CFLAGS = -D_POSIX_C_SOURCE=200112L -Wall -Wextra -std=c11
LDFLAGS = -pthread

all: client server

client: client.c common.c common.h
	$(CC) $(CFLAGS) client.c common.c -o client $(LDFLAGS)

server: server.c common.c common.h
	$(CC) $(CFLAGS) server.c common.c -o server $(LDFLAGS)

clean:
	rm -f client server
