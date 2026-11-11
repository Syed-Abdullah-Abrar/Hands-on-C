# Makefile for Lab 05: Binary Analysis & Inspection
CC ?= gcc
CFLAGS = -std=c99 -Wall -Wextra -Werror -pedantic -Wstrict-prototypes -Wmissing-prototypes -g

TARGETS = target target_stripped

.PHONY: all clean test

all: $(TARGETS)

target: target.c
	$(CC) $(CFLAGS) $< -o $@

target_stripped: target
	cp target target_stripped
	strip --strip-all target_stripped

clean:
	rm -f $(TARGETS) *.o *.log core.*

test: all
	bash test.sh
