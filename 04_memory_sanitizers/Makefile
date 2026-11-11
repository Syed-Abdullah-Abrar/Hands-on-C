# Makefile for Lab 04: Memory Sanitizers
CC ?= gcc
BASE_CFLAGS = -std=c99 -Wall -Wextra -Werror -pedantic -Wstrict-prototypes -Wmissing-prototypes -g3
SAN_CFLAGS = $(BASE_CFLAGS) -fsanitize=address,undefined -fno-omit-frame-pointer
DBG_CFLAGS = $(BASE_CFLAGS) -O0 -fno-omit-frame-pointer

SAN_TARGETS = list_broken_asan list_fixed_asan hash_broken_asan hash_fixed_asan
DBG_TARGETS = list_broken_dbg list_fixed_dbg hash_broken_dbg hash_fixed_dbg

.PHONY: all clean test

all: $(SAN_TARGETS) $(DBG_TARGETS)

# ASan/UBSan instrumented binaries
list_broken_asan: list_broken.c
	$(CC) $(SAN_CFLAGS) $< -o $@

list_fixed_asan: list_fixed.c
	$(CC) $(SAN_CFLAGS) $< -o $@

hash_broken_asan: hash_broken.c
	$(CC) $(SAN_CFLAGS) $< -o $@

hash_fixed_asan: hash_fixed.c
	$(CC) $(SAN_CFLAGS) $< -o $@

# Debug binaries for Valgrind inspection
list_broken_dbg: list_broken.c
	$(CC) $(DBG_CFLAGS) $< -o $@

list_fixed_dbg: list_fixed.c
	$(CC) $(DBG_CFLAGS) $< -o $@

hash_broken_dbg: hash_broken.c
	$(CC) $(DBG_CFLAGS) $< -o $@

hash_fixed_dbg: hash_fixed.c
	$(CC) $(DBG_CFLAGS) $< -o $@

clean:
	rm -f $(SAN_TARGETS) $(DBG_TARGETS) *.o *.log core.* vgcore.*

test: all
	bash test.sh
