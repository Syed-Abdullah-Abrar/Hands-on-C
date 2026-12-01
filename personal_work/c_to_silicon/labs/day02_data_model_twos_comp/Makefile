# ==============================================================================
# Day 02 Makefile — Data Models, Endianness & Z/2^wZ vs Signed Overflow UB
# ==============================================================================

include ../../mk/toolchain.mk

ISA_SRC := ex02_twos_comp_codec.c

TARGETS := \
	$(BUILD_DIR)/ref_object_bytes \
	$(BUILD_DIR)/ref_ub_vrp_O0 \
	$(BUILD_DIR)/ref_ub_vrp_O2 \
	$(BUILD_DIR)/ex02_twos_comp_codec

.PHONY: all test check-drills sanitize valgrind isa mca clean

all: $(BUILD_DIR) $(TARGETS)

$(BUILD_DIR)/ref_object_bytes: ref_object_bytes.c
	$(CC) $(CFLAGS_RELEASE) $< -o $@

$(BUILD_DIR)/ref_ub_vrp_O0: ref_ub_vrp_trap.c
	$(CC) $(CFLAGS_DEBUG) $< -o $@

$(BUILD_DIR)/ref_ub_vrp_O2: ref_ub_vrp_trap.c
	$(CC) $(CFLAGS_RELEASE) $< -o $@

$(BUILD_DIR)/ex02_twos_comp_codec: ex02_twos_comp_codec.c
	$(CC) $(CFLAGS_DEBUG) $< -o $@

test: all
	@bash ./test_day02.sh 0

check-drills: all
	@bash ./test_day02.sh 1

sanitize: $(BUILD_DIR)
	$(CC) $(CFLAGS_SANITIZE) ref_object_bytes.c -o $(BUILD_DIR)/ref_object_bytes_san
	$(CC) $(CFLAGS_SANITIZE) ex02_twos_comp_codec.c -o $(BUILD_DIR)/ex02_twos_comp_codec_san
	@$(BUILD_DIR)/ref_object_bytes_san >/dev/null
	@$(BUILD_DIR)/ex02_twos_comp_codec_san >/dev/null
	@echo "[PASS] Day 02 ASan+UBSan clean."

valgrind: all
	@$(VALGRIND) $(VALGRIND_FLAGS) $(BUILD_DIR)/ref_object_bytes >/dev/null
	@$(VALGRIND) $(VALGRIND_FLAGS) $(BUILD_DIR)/ex02_twos_comp_codec >/dev/null
	@echo "[PASS] Day 02 Valgrind Memcheck clean."

isa: isa-common
mca: mca-common

clean:
	rm -rf $(BUILD_DIR)
