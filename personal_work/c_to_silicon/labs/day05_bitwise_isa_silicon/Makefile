# ==============================================================================
# Day 05 Makefile — Bitwise Algebra, 4-ISA Asm & Alder Lake P/E-Core Silicon
# ==============================================================================

include ../../mk/toolchain.mk

ISA_SRC := isa_showcase.c

TARGETS := \
	$(BUILD_DIR)/bench_pe_generic \
	$(BUILD_DIR)/bench_pe_alderlake \
	$(BUILD_DIR)/ref_cache_ladder \
	$(BUILD_DIR)/ex05_bit_engine

.PHONY: all test check-drills sanitize valgrind isa mca clean

all: $(BUILD_DIR) $(TARGETS)

$(BUILD_DIR)/bench_pe_generic: bench_pe_cores.c
	$(CC) $(CFLAGS_RELEASE) $< -o $@

$(BUILD_DIR)/bench_pe_alderlake: bench_pe_cores.c
	$(CC) $(CFLAGS_NATIVE) $< -o $@

$(BUILD_DIR)/ref_cache_ladder: ref_cache_ladder.c
	$(CC) $(CFLAGS_NATIVE) $< -o $@

$(BUILD_DIR)/ex05_bit_engine: ex05_bit_engine.c
	$(CC) $(CFLAGS_DEBUG) $< -o $@

test: all isa
	@bash ./test_day05.sh 0

check-drills: all
	@bash ./test_day05.sh 1

sanitize: $(BUILD_DIR)
	$(CC) $(CFLAGS_SANITIZE) bench_pe_cores.c -o $(BUILD_DIR)/bench_pe_san
	$(CC) $(CFLAGS_SANITIZE) ex05_bit_engine.c -o $(BUILD_DIR)/ex05_bit_engine_san
	@$(BUILD_DIR)/bench_pe_san 100000 >/dev/null
	@$(BUILD_DIR)/ex05_bit_engine_san >/dev/null
	@echo "[PASS] Day 05 ASan+UBSan clean."

valgrind: all
	@$(VALGRIND) $(VALGRIND_FLAGS) $(BUILD_DIR)/bench_pe_generic 50000 >/dev/null
	@$(VALGRIND) $(VALGRIND_FLAGS) $(BUILD_DIR)/ex05_bit_engine >/dev/null
	@echo "[PASS] Day 05 Valgrind Memcheck clean."

isa: isa-common
mca: mca-common

clean:
	rm -rf $(BUILD_DIR)
