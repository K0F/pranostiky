# Deterministický generátor pranostik. Čistý C99, bez závislostí.
CC ?= cc
CFLAGS ?= -O2 -std=c99 -Wall -Wextra -Werror -pedantic

all: pranostiky

pranostiky: pranostiky.c
	$(CC) $(CFLAGS) $< -o $@

test: pranostiky
	sh ./test.sh

clean:
	rm -f pranostiky

.PHONY: all test clean
