# ==============================================================================
# Day 07 Makefile — Capstone B: RIFT Binary Storage Foundation (-MMD -MP)
# ==============================================================================

include ../../mk/toolchain.mk

CFLAGS_DEBUG    += -Iinclude -MMD -MP
CFLAGS_RELEASE  += -Iinclude -MMD -MP
CFLAGS_SANITIZE += -Iinclude

ISA_SRC := src/rift_endian.c
CLANG_EXTRA_INC := -Iinclude

SRCS := \
	src/rift_checked_math.c \
	src/rift_endian.c \
	src/rift_crc32.c \
	src/ex07_record_header.c \
	tests/test_rift_m2.c

OBJS := \
	$(BUILD_DIR)/rift_checked_math.o \
	$(BUILD_DIR)/rift_endian.o \
	$(BUILD_DIR)/rift_crc32.o \
	$(BUILD_DIR)/ex07_record_header.o \
	$(BUILD_DIR)/test_rift_m2.o

DEPS := $(OBJS:.o=.d)

.PHONY: all test check-drills sanitize valgrind isa mca clean

all: $(BUILD_DIR) $(BUILD_DIR)/test_rift_m2

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS_DEBUG) -c $< -o $@

$(BUILD_DIR)/test_rift_m2.o: tests/test_rift_m2.c | $(BUILD_DIR)
	$(CC) $(CFLAGS_DEBUG) -c $< -o $@

$(BUILD_DIR)/test_rift_m2: $(OBJS)
	$(CC) $(CFLAGS_DEBUG) $^ -o $@

test: all isa
	@bash ./test_day07.sh 0

check-drills: all
	@bash ./test_day07.sh 1

sanitize: $(BUILD_DIR)
	$(CC) $(CFLAGS_SANITIZE) $(SRCS) -o $(BUILD_DIR)/test_rift_m2_san
	@$(BUILD_DIR)/test_rift_m2_san >/dev/null
	@echo "[PASS] Day 07 RIFT Foundation ASan+UBSan clean."

valgrind: all
	@$(VALGRIND) $(VALGRIND_FLAGS) $(BUILD_DIR)/test_rift_m2 >/dev/null
	@echo "[PASS] Day 07 RIFT Foundation Valgrind Memcheck clean."

isa: $(ISA_DIR)
	@for tgt in $(ISA_TARGETS); do \
		$(CLANG) --target=$$tgt -std=c99 -ffreestanding -Wall -Wextra -Werror -pedantic \
			-I$(ROOT_INC) $(CLANG_EXTRA_INC) -O2 -S $(ISA_SRC) -o $(ISA_DIR)/rift_endian_$$tgt.s; \
		$(CLANG) --target=$$tgt -std=c99 -ffreestanding -Wall -Wextra -Werror -pedantic \
			-I$(ROOT_INC) $(CLANG_EXTRA_INC) -O2 -c $(ISA_SRC) -o $(ISA_DIR)/rift_endian_$$tgt.o; \
		$(LLVM_OBJDUMP) -dr $(ISA_DIR)/rift_endian_$$tgt.o > $(ISA_DIR)/rift_endian_$$tgt.dis; \
	done
	@$(CLANG) --target=x86_64-linux-gnu -march=alderlake -std=c99 -ffreestanding \
		-Wall -Wextra -Werror -pedantic -I$(ROOT_INC) $(CLANG_EXTRA_INC) -O2 -S $(ISA_SRC) \
		-o $(ISA_DIR)/rift_endian_x86_64_alderlake.s
	@echo "[ISA] Generated Day 07 LE vs BE endian codec assembly in $(ISA_DIR)/"

mca: isa
	@$(LLVM_MCA) -mcpu=alderlake -iterations=100 $(ISA_DIR)/rift_endian_x86_64_alderlake.s \
		> $(ISA_DIR)/rift_endian_mca_pcore.txt
	@$(LLVM_MCA) -mcpu=gracemont -iterations=100 $(ISA_DIR)/rift_endian_x86_64_alderlake.s \
		> $(ISA_DIR)/rift_endian_mca_ecore.txt
	@echo "[MCA] Generated Day 07 P-core & E-core pipeline reports in $(ISA_DIR)/"

clean:
	rm -rf $(BUILD_DIR)

-include $(DEPS)
