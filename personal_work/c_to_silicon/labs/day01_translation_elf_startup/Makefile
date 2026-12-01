# ==============================================================================
# Day 01 Makefile — Translation Phases, ELF64 Relocations & No-Libc Startup
# ==============================================================================

include ../../mk/toolchain.mk

ISA_SRC := ex01_reloc_probe.c

TARGETS := \
	$(BUILD_DIR)/ref_pp_phases \
	$(BUILD_DIR)/ref_nolibc_linux \
	$(BUILD_DIR)/ex01_reloc_probe

.PHONY: all test check-drills sanitize valgrind isa mca clean

all: $(BUILD_DIR) $(TARGETS)

$(BUILD_DIR)/ref_pp_phases: ref_pp_phases.c
	$(CC) $(CFLAGS_RELEASE) $< -o $@

$(BUILD_DIR)/start_x86_64.o: start_x86_64.S | $(BUILD_DIR)
	$(CC) -c $< -o $@

$(BUILD_DIR)/ref_nolibc_linux.o: ref_nolibc_linux.c | $(BUILD_DIR)
	$(CC) $(C99_STRICT_FLAGS) -ffreestanding -fno-stack-protector -fno-pie -O2 -c $< -o $@

$(BUILD_DIR)/ref_nolibc_linux: $(BUILD_DIR)/start_x86_64.o $(BUILD_DIR)/ref_nolibc_linux.o
	$(LD) -m elf_x86_64 -nostdlib $^ -o $@

$(BUILD_DIR)/ex01_reloc_probe: ex01_reloc_probe.c
	$(CC) $(CFLAGS_DEBUG) $< -o $@

test: all
	@bash ./test_day01.sh 0

check-drills: all
	@bash ./test_day01.sh 1

sanitize: $(BUILD_DIR)
	$(CC) $(CFLAGS_SANITIZE) ref_pp_phases.c -o $(BUILD_DIR)/ref_pp_phases_san
	$(CC) $(CFLAGS_SANITIZE) ex01_reloc_probe.c -o $(BUILD_DIR)/ex01_reloc_probe_san
	@$(BUILD_DIR)/ref_pp_phases_san >/dev/null
	@$(BUILD_DIR)/ex01_reloc_probe_san >/dev/null
	@echo "[PASS] Day 01 ASan+UBSan clean."

valgrind: all
	@$(VALGRIND) $(VALGRIND_FLAGS) $(BUILD_DIR)/ref_pp_phases >/dev/null
	@$(VALGRIND) $(VALGRIND_FLAGS) $(BUILD_DIR)/ex01_reloc_probe >/dev/null
	@echo "[PASS] Day 01 Valgrind Memcheck clean."

isa: isa-common
mca: mca-common

clean:
	rm -rf $(BUILD_DIR)
