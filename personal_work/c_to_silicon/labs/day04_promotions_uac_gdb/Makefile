# ==============================================================================
# Day 04 Makefile — Integer Promotions, UAC, Division Bias & GDB Triage
# ==============================================================================

include ../../mk/toolchain.mk

ISA_SRC := ex04_gdb_target.c

TARGETS := \
	$(BUILD_DIR)/ref_uac_mechanics_debug \
	$(BUILD_DIR)/ref_uac_mechanics_O2 \
	$(BUILD_DIR)/ex04_gdb_target

.PHONY: all test check-drills sanitize valgrind isa mca clean

all: $(BUILD_DIR) $(TARGETS)

$(BUILD_DIR)/ref_uac_mechanics_debug: ref_uac_mechanics.c
	$(CC) $(CFLAGS_DEBUG) $< -o $@

$(BUILD_DIR)/ref_uac_mechanics_O2: ref_uac_mechanics.c
	$(CC) $(CFLAGS_RELEASE) -fno-inline $< -o $@

$(BUILD_DIR)/ex04_gdb_target: ex04_gdb_target.c
	$(CC) $(CFLAGS_DEBUG) $< -o $@

test: all
	@bash ./test_day04.sh 0

check-drills: all
	@bash ./test_day04.sh 1

sanitize: $(BUILD_DIR)
	$(CC) $(CFLAGS_SANITIZE) ref_uac_mechanics.c -o $(BUILD_DIR)/ref_uac_mechanics_san
	$(CC) $(CFLAGS_SANITIZE) ex04_gdb_target.c -o $(BUILD_DIR)/ex04_gdb_target_san
	@$(BUILD_DIR)/ref_uac_mechanics_san >/dev/null
	@$(BUILD_DIR)/ex04_gdb_target_san >/dev/null
	@echo "[PASS] Day 04 ASan+UBSan clean."

valgrind: all
	@$(VALGRIND) $(VALGRIND_FLAGS) $(BUILD_DIR)/ref_uac_mechanics_debug >/dev/null
	@$(VALGRIND) $(VALGRIND_FLAGS) $(BUILD_DIR)/ex04_gdb_target >/dev/null
	@echo "[PASS] Day 04 Valgrind Memcheck clean."

isa: isa-common
mca: mca-common

clean:
	rm -rf $(BUILD_DIR)
