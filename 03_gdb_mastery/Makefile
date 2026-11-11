# Makefile for Lab 03: GDB Mastery
CC ?= gcc
CFLAGS = -std=c99 -Wall -Wextra -Werror -pedantic -Wstrict-prototypes -Wmissing-prototypes -g3 -O0 -fno-omit-frame-pointer

TARGETS = segfault infinite_recursion corrupted_pointer struct_alignment

.PHONY: all clean test

all: $(TARGETS)

segfault: segfault.c
	$(CC) $(CFLAGS) $< -o $@

infinite_recursion: infinite_recursion.c
	$(CC) $(CFLAGS) $< -o $@

corrupted_pointer: corrupted_pointer.c
	$(CC) $(CFLAGS) $< -o $@

struct_alignment: struct_alignment.c
	$(CC) $(CFLAGS) $< -o $@

clean:
	rm -f $(TARGETS) *.o *.log core.* vgcore.*

test: all
	bash test.sh
