CC      ?= gcc
CFLAGS  ?= -O2 -Wall -Wextra -std=gnu11
LDFLAGS ?=

BIN = res-echo bench

all: $(BIN)

res-echo: main.o server.o connpool.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

bench: bench.c
	$(CC) $(CFLAGS) -o $@ bench.c $(LDFLAGS)

%.o: %.c server.h connpool.h
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(BIN) *.o

.PHONY: all clean
