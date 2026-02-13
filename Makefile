CC = gcc
CFLAGS = -Wall -g

all: server client

server: server.c calc.c add.c sub.c mul.c div.c logger.c
	$(CC) $(CFLAGS) -o server server.c calc.c add.c sub.c mul.c div.c logger.c -lm -lrt -lpthread

client: client.c calc.c add.c sub.c mul.c div.c logger.c
	$(CC) $(CFLAGS) -o client client.c calc.c add.c sub.c mul.c div.c logger.c -lm -lrt -lpthread

clean:
	rm -f server client *.o history.log
