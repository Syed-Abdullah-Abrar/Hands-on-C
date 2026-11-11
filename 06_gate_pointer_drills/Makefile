# ==============================================================================
# Makefile — Lab 06: GATE CSE Pointer & Systems Memory Drills Gauntlet
# ==============================================================================
# Targets:
#   all      - Compiles the gauntlet executable with strict C99 standards
#   sanitize - Compiles with AddressSanitizer and UndefinedBehaviorSanitizer
#   test     - Executes automated non-interactive verification test.sh
#   clean    - Removes all compiled binaries, object files, and test artifacts
# ==============================================================================

CC ?= gcc
CFLAGS = -std=c99 -Wall -Wextra -Werror -pedantic -Wstrict-prototypes -Wmissing-prototypes -g3
SANFLAGS = -fsanitize=address,undefined -g3

TARGET = gauntlet
SAN_TARGET = gauntlet_asan

.PHONY: all sanitize test clean

all: $(TARGET)

$(TARGET): gauntlet.c
	$(CC) $(CFLAGS) $< -o $@

sanitize: gauntlet.c
	$(CC) $(CFLAGS) $(SANFLAGS) $< -o $(SAN_TARGET)

test: all
	@chmod +x test.sh
	./test.sh

clean:
	rm -f $(TARGET) $(SAN_TARGET) *.o
