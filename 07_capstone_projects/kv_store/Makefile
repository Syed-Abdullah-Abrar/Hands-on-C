CC ?= gcc
BASE_CFLAGS = -std=c99 -Wall -Wextra -Werror -pedantic -Wstrict-prototypes -Wmissing-prototypes -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE -Iinclude
CFLAGS ?= $(BASE_CFLAGS) -O2 -g

# Multi-profile compilation flags
DEBUG_CFLAGS    = $(BASE_CFLAGS) -g3 -O0 -DDEBUG
SANITIZE_CFLAGS = $(BASE_CFLAGS) -fsanitize=address,undefined -g3
RELEASE_CFLAGS  = $(BASE_CFLAGS) -O3 -DNDEBUG

TARGET_LIB = libkv_store.a
TEST_BIN = tests/test_kv_store

SRCS = src/kv_store.c src/crc32.c
OBJS = $(SRCS:.c=.o)

all: $(TARGET_LIB) $(TEST_BIN)

$(TARGET_LIB): $(OBJS)
	ar rcs $@ $^

src/%.o: src/%.c include/kv_store.h include/crc32.h
	$(CC) $(CFLAGS) -c $< -o $@

$(TEST_BIN): tests/test_kv_store.c $(TARGET_LIB)
	$(CC) $(CFLAGS) $< -L. -lkv_store -o $@

debug: clean
	$(MAKE) CFLAGS="$(DEBUG_CFLAGS)" all

sanitize: clean
	$(MAKE) CFLAGS="$(SANITIZE_CFLAGS)" all

release: clean
	$(MAKE) CFLAGS="$(RELEASE_CFLAGS)" all

test: $(TEST_BIN)
	bash test.sh

clean:
	rm -f src/*.o $(TARGET_LIB) $(TEST_BIN) /tmp/test_kv_store_db.bin*

.PHONY: all debug sanitize release test clean
