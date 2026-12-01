# ==============================================================================
# Day 03 Makefile — IEEE 754 Floating-Point Lattice, AST & Sequence Points
# ==============================================================================

include ../../mk/toolchain.mk

ISA_SRC := ex03_fp_and_ast.c

TARGETS := \
	$(BUILD_DIR)/ref_ieee754_probe \
	$(BUILD_DIR)/ex03_fp_and_ast

.PHONY: all test check-drills sanitize valgrind isa mca clean

all: $(BUILD_DIR) $(TARGETS)

$(BUILD_DIR)/ref_ieee754_probe: ref_ieee754_probe.c
	$(CC) $(CFLAGS_RELEASE) $< -lm -o $@

$(BUILD_DIR)/ex03_fp_and_ast: ex03_fp_and_ast.c
	$(CC) $(CFLAGS_DEBUG) $< -o $@

test: all
	@bash ./test_day03.sh 0

check-drills: all
	@bash ./test_day03.sh 1

sanitize: $(BUILD_DIR)
	$(CC) $(CFLAGS_SANITIZE) ref_ieee754_probe.c -lm -o $(BUILD_DIR)/ref_ieee754_probe_san
	$(CC) $(CFLAGS_SANITIZE) ex03_fp_and_ast.c -o $(BUILD_DIR)/ex03_fp_and_ast_san
	@$(BUILD_DIR)/ref_ieee754_probe_san >/dev/null
	@$(BUILD_DIR)/ex03_fp_and_ast_san >/dev/null
	@echo "[PASS] Day 03 ASan+UBSan clean."

valgrind: all
	@$(VALGRIND) $(VALGRIND_FLAGS) $(BUILD_DIR)/ref_ieee754_probe >/dev/null
	@$(VALGRIND) $(VALGRIND_FLAGS) $(BUILD_DIR)/ex03_fp_and_ast >/dev/null
	@echo "[PASS] Day 03 Valgrind Memcheck clean."

isa: isa-common
mca: mca-common

clean:
	rm -rf $(BUILD_DIR)
