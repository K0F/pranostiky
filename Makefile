# LLM maintained.
CC ?= cc
CFLAGS ?= -O2 -std=c99 -Wall -Wextra -Werror

all: pranostiky

pranostiky: pranostiky.c
	$(CC) $(CFLAGS) $< -o $@

clean:
	rm -f pranostiky

.PHONY: all clean
