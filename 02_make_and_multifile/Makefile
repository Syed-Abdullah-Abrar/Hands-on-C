# ==============================================================================
# Makefile — Lab 02: GNU Make, Modular Multi-File Architecture & Dependencies
# ==============================================================================
# Demonstrates:
#   - Separate compilation and translation unit linkage
#   - Header dependency tracking using gcc -MMD -MP
#   - Multi-profile compilation (debug, sanitize, release)
# ==============================================================================

CC ?= gcc
BASE_CFLAGS = -std=c99 -Wall -Wextra -Werror -pedantic -Wstrict-prototypes -Wmissing-prototypes -Iinclude
DEPFLAGS = -MMD -MP

SRCS = src/vector.c src/math_utils.c src/main.c

# Profile compilation flags
DEBUG_CFLAGS     = $(BASE_CFLAGS) -g3 -O0 -DDEBUG
SANITIZE_CFLAGS  = $(BASE_CFLAGS) -fsanitize=address,undefined -g3
SANITIZE_LDFLAGS = -fsanitize=address,undefined
RELEASE_CFLAGS   = $(BASE_CFLAGS) -O3 -DNDEBUG

# Output directories per profile
DEBUG_DIR    = build/debug
SANITIZE_DIR = build/sanitize
RELEASE_DIR  = build/release

# Object files per profile
DEBUG_OBJS    = $(patsubst src/%.c, $(DEBUG_DIR)/%.o, $(SRCS))
SANITIZE_OBJS = $(patsubst src/%.c, $(SANITIZE_DIR)/%.o, $(SRCS))
RELEASE_OBJS  = $(patsubst src/%.c, $(RELEASE_DIR)/%.o, $(SRCS))

.PHONY: all debug sanitize release clean test

all: release

debug: $(DEBUG_DIR)/app

sanitize: $(SANITIZE_DIR)/app

release: $(RELEASE_DIR)/app

# Debug Profile Rules
$(DEBUG_DIR)/app: $(DEBUG_OBJS)
	@mkdir -p $(@D)
	$(CC) $(DEBUG_CFLAGS) $^ -o $@

$(DEBUG_DIR)/%.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(DEPFLAGS) $(DEBUG_CFLAGS) -c $< -o $@

# Sanitize Profile Rules
$(SANITIZE_DIR)/app: $(SANITIZE_OBJS)
	@mkdir -p $(@D)
	$(CC) $(SANITIZE_CFLAGS) $(SANITIZE_LDFLAGS) $^ -o $@

$(SANITIZE_DIR)/%.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(DEPFLAGS) $(SANITIZE_CFLAGS) -c $< -o $@

# Release Profile Rules
$(RELEASE_DIR)/app: $(RELEASE_OBJS)
	@mkdir -p $(@D)
	$(CC) $(RELEASE_CFLAGS) $^ -o $@

$(RELEASE_DIR)/%.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(DEPFLAGS) $(RELEASE_CFLAGS) -c $< -o $@

# Automatic dependency inclusion (-include ignores missing files on clean build)
-include $(wildcard $(DEBUG_DIR)/*.d) $(wildcard $(SANITIZE_DIR)/*.d) $(wildcard $(RELEASE_DIR)/*.d)

test:
	@chmod +x test.sh
	./test.sh

clean:
	rm -rf build
