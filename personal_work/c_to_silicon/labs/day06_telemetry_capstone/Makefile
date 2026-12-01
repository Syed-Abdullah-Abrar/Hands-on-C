# ==============================================================================
# Day 06 Makefile — Capstone A: 32-Bit Binary Telemetry Header Engine (-MMD -MP)
# ==============================================================================

include ../../mk/toolchain.mk

CFLAGS_DEBUG   += -Iinclude -MMD -MP
CFLAGS_RELEASE += -Iinclude -MMD -MP
CFLAGS_SANITIZE += -Iinclude

ISA_SRC := src/telemetry.c
CLANG_EXTRA_INC := -Iinclude

OBJ_FILES := $(BUILD_DIR)/telemetry.o $(BUILD_DIR)/test_telemetry.o
DEP_FILES := $(OBJ_FILES:.o=.d)

.PHONY: all test check-drills sanitize valgrind isa mca clean

all: $(BUILD_DIR) $(BUILD_DIR)/test_telemetry

$(BUILD_DIR)/telemetry.o: src/telemetry.c | $(BUILD_DIR)
	$(CC) $(CFLAGS_DEBUG) -c $< -o $@

$(BUILD_DIR)/test_telemetry.o: tests/test_telemetry.c | $(BUILD_DIR)
	$(CC) $(CFLAGS_DEBUG) -c $< -o $@

$(BUILD_DIR)/test_telemetry: $(OBJ_FILES)
	$(CC) $(CFLAGS_DEBUG) $^ -o $@

test: all
	@bash ./test_day06.sh 0

check-drills: all
	@bash ./test_day06.sh 1

sanitize: $(BUILD_DIR)
	$(CC) $(CFLAGS_SANITIZE) src/telemetry.c tests/test_telemetry.c -o $(BUILD_DIR)/test_telemetry_san
	@$(BUILD_DIR)/test_telemetry_san >/dev/null
	@echo "[PASS] Day 06 Telemetry Capstone ASan+UBSan clean."

valgrind: all
	@$(VALGRIND) $(VALGRIND_FLAGS) $(BUILD_DIR)/test_telemetry >/dev/null
	@echo "[PASS] Day 06 Telemetry Capstone Valgrind Memcheck clean."

isa: $(ISA_DIR)
	@for tgt in $(ISA_TARGETS); do \
		$(CLANG) --target=$$tgt -std=c99 -ffreestanding -Wall -Wextra -Werror -pedantic \
			-I$(ROOT_INC) $(CLANG_EXTRA_INC) -O2 -S $(ISA_SRC) -o $(ISA_DIR)/telemetry_$$tgt.s; \
		$(CLANG) --target=$$tgt -std=c99 -ffreestanding -Wall -Wextra -Werror -pedantic \
			-I$(ROOT_INC) $(CLANG_EXTRA_INC) -O2 -c $(ISA_SRC) -o $(ISA_DIR)/telemetry_$$tgt.o; \
		$(LLVM_OBJDUMP) -dr $(ISA_DIR)/telemetry_$$tgt.o > $(ISA_DIR)/telemetry_$$tgt.dis; \
	done
	@$(CLANG) --target=x86_64-linux-gnu -march=alderlake -std=c99 -ffreestanding \
		-Wall -Wextra -Werror -pedantic -I$(ROOT_INC) $(CLANG_EXTRA_INC) -O2 -S $(ISA_SRC) \
		-o $(ISA_DIR)/telemetry_x86_64_alderlake.s
	@echo "[ISA] Generated Day 06 4-ISA telemetry assembly in $(ISA_DIR)/"

mca: isa
	@$(LLVM_MCA) -mcpu=alderlake -iterations=100 $(ISA_DIR)/telemetry_x86_64_alderlake.s \
		> $(ISA_DIR)/telemetry_mca_pcore.txt
	@$(LLVM_MCA) -mcpu=gracemont -iterations=100 $(ISA_DIR)/telemetry_x86_64_alderlake.s \
		> $(ISA_DIR)/telemetry_mca_ecore.txt
	@echo "[MCA] Generated Day 06 P-core & E-core pipeline reports in $(ISA_DIR)/"

clean:
	rm -rf $(BUILD_DIR)

-include $(DEP_FILES)
