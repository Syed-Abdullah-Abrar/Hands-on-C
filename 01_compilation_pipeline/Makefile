# ==============================================================================
# Makefile — Lab 01: The C Compilation Pipeline
# ==============================================================================
# Demonstrates 4 stages of C compilation:
#   1. Preprocessing:      .c -> .i   (Macro expansion, line markers, headers)
#   2. Compilation:        .c -> .s   (AST translation to x86_64 assembly)
#   3. Assembly:           .c -> .o   (Relocatable ELF object with relocations)
#   4. Linking:            .o -> bin  (Hosted via gcc driver & freestanding via ld)
# ==============================================================================

CC ?= gcc
CFLAGS = -std=c99 -Wall -Wextra -Werror -pedantic -Wstrict-prototypes -Wmissing-prototypes
LD ?= ld
LDFLAGS_FREESTANDING = -m elf_x86_64

TARGETS = pipeline.i pipeline_O0.s pipeline_O2.s pipeline.o pipeline freestanding.o freestanding

.PHONY: all clean test

all: $(TARGETS)

# Stage 1: Preprocessor expansion (-E)
pipeline.i: pipeline.c
	$(CC) -E $(CFLAGS) $< -o $@

# Stage 2A: Assembly generation with zero optimizations (-S -O0)
pipeline_O0.s: pipeline.c
	$(CC) -S -O0 -std=c99 -fno-inline $< -o $@

# Stage 2B: Assembly generation with standard optimizations (-S -O2)
pipeline_O2.s: pipeline.c
	$(CC) -S -O2 -std=c99 $< -o $@

# Stage 3: Assembler emission of relocatable ELF object (-c)
pipeline.o: pipeline.c
	$(CC) -c $(CFLAGS) $< -o $@

# Stage 4A: Hosted dynamic linking via GCC driver
pipeline: pipeline.o
	$(CC) $(CFLAGS) $< -o $@

# Stage 3B (Freestanding): Relocatable ELF object without stack protector/libc
freestanding.o: freestanding.c
	$(CC) -c $(CFLAGS) -fno-stack-protector $< -o $@

# Stage 4B (Freestanding): Raw static linking via GNU ld without libc runtime
freestanding: freestanding.o
	$(LD) $(LDFLAGS_FREESTANDING) $< -o $@

test: all
	@chmod +x test.sh
	./test.sh

clean:
	rm -f $(TARGETS)
