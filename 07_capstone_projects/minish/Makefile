CC ?= gcc
BASE_CFLAGS = -std=c99 -Wall -Wextra -Werror -pedantic -Wstrict-prototypes -Wmissing-prototypes -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE -Iinclude
CFLAGS ?= $(BASE_CFLAGS) -O2 -g

# Multi-profile compilation flags
DEBUG_CFLAGS    = $(BASE_CFLAGS) -g3 -O0 -DDEBUG
SANITIZE_CFLAGS = $(BASE_CFLAGS) -fsanitize=address,undefined -g3
RELEASE_CFLAGS  = $(BASE_CFLAGS) -O3 -DNDEBUG

TARGET = minish
SRCS = src/main.c src/shell.c src/parse.c src/builtin.c
OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $@

src/%.o: src/%.c include/shell.h include/parse.h include/builtin.h
	$(CC) $(CFLAGS) -c $< -o $@

debug: clean
	$(MAKE) CFLAGS="$(DEBUG_CFLAGS)" all

sanitize: clean
	$(MAKE) CFLAGS="$(SANITIZE_CFLAGS)" all

release: clean
	$(MAKE) CFLAGS="$(RELEASE_CFLAGS)" all

test: $(TARGET)
	bash test.sh

clean:
	rm -f src/*.o $(TARGET) test_output_*.txt

.PHONY: all debug sanitize release test clean
