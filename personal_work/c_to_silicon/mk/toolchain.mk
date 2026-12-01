# ==============================================================================
# mk/toolchain.mk — Shared Strict ISO C99, Sanitizer, Valgrind & 4-ISA Rules
# ==============================================================================
# Included by per-day lab Makefiles (`include ../../mk/toolchain.mk`).
# Enforces ~/.agents/rules/c-systems.md strictly:
#   -std=c99 -Wall -Wextra -Werror -pedantic -Wstrict-prototypes -Wmissing-prototypes
# ==============================================================================

CC           ?= gcc
CLANG        ?= clang
LD           ?= ld
OBJDUMP      ?= objdump
READELF      ?= readelf
NM           ?= nm
LLVM_OBJDUMP ?= llvm-objdump-21
LLVM_READELF ?= llvm-readelf-21
LLVM_MCA     ?= llvm-mca-21
VALGRIND     ?= valgrind

ROOT_INC := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/../include)

C99_STRICT_FLAGS := -std=c99 -Wall -Wextra -Werror -pedantic \
                    -Wstrict-prototypes -Wmissing-prototypes \
                    -Wconversion -Wsign-conversion -Wshadow -Wundef \
                    -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE \
                    -I$(ROOT_INC)

CFLAGS_DEBUG    := $(C99_STRICT_FLAGS) -O0 -g3 -fno-omit-frame-pointer
CFLAGS_RELEASE  := $(C99_STRICT_FLAGS) -O2 -g -DNDEBUG
CFLAGS_NATIVE   := $(C99_STRICT_FLAGS) -O2 -g -march=alderlake -DNDEBUG
CFLAGS_SANITIZE := -std=c99 -Wall -Wextra -pedantic \
                   -Wstrict-prototypes -Wmissing-prototypes \
                   -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE -I$(ROOT_INC) \
                   -O1 -g3 -fno-omit-frame-pointer \
                   -fsanitize=address,undefined -fno-sanitize-recover=all

VALGRIND_FLAGS  := --tool=memcheck --leak-check=full --show-leak-kinds=all \
                   --track-origins=yes --error-exitcode=1 -q

ISA_TARGETS := x86_64-linux-gnu aarch64-linux-gnu aarch64_be-linux-gnu riscv64-linux-gnu

BUILD_DIR ?= build
ISA_DIR   ?= build/isa

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

$(ISA_DIR):
	@mkdir -p $(ISA_DIR)

# Helper rule: emit 4-ISA freestanding assembly (.s), ELF objects (.o), and
# relocation-annotated disassembly (.dis) for $(ISA_SRC) when defined by a lab.
.PHONY: isa-common mca-common
isa-common: $(ISA_DIR)
	@if [ -n "$(ISA_SRC)" ]; then \
		for tgt in $(ISA_TARGETS); do \
			$(CLANG) --target=$$tgt -std=c99 -ffreestanding -Wall -Wextra -Werror -pedantic \
				-I$(ROOT_INC) -O2 -S $(ISA_SRC) -o $(ISA_DIR)/$$(basename $(ISA_SRC) .c)_$$tgt.s; \
			$(CLANG) --target=$$tgt -std=c99 -ffreestanding -Wall -Wextra -Werror -pedantic \
				-I$(ROOT_INC) -O2 -c $(ISA_SRC) -o $(ISA_DIR)/$$(basename $(ISA_SRC) .c)_$$tgt.o; \
			$(LLVM_OBJDUMP) -dr $(ISA_DIR)/$$(basename $(ISA_SRC) .c)_$$tgt.o \
				> $(ISA_DIR)/$$(basename $(ISA_SRC) .c)_$$tgt.dis; \
		done; \
		$(CLANG) --target=x86_64-linux-gnu -march=alderlake -std=c99 -ffreestanding \
			-Wall -Wextra -Werror -pedantic -I$(ROOT_INC) -O2 -S $(ISA_SRC) \
			-o $(ISA_DIR)/$$(basename $(ISA_SRC) .c)_x86_64_alderlake.s; \
		echo "[ISA] Generated 4-ISA + Alder Lake assembly & ELF disassembly in $(ISA_DIR)/"; \
	fi

mca-common: isa-common
	@if [ -n "$(ISA_SRC)" ]; then \
		base=$$(basename $(ISA_SRC) .c); \
		$(LLVM_MCA) -mcpu=alderlake -iterations=100 $(ISA_DIR)/$${base}_x86_64_alderlake.s \
			> $(ISA_DIR)/$${base}_mca_pcore_alderlake.txt; \
		$(LLVM_MCA) -mcpu=gracemont -iterations=100 $(ISA_DIR)/$${base}_x86_64_alderlake.s \
			> $(ISA_DIR)/$${base}_mca_ecore_gracemont.txt; \
		echo "[MCA] Generated Golden Cove (P-core) & Gracemont (E-core) pipeline reports in $(ISA_DIR)/"; \
	fi
