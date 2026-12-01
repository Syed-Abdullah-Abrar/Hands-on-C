# ==============================================================================
# Master Makefile — C-to-Silicon 7-Day Systems Engineering Starter Pack
# ==============================================================================

LAB_DIRS := \
	labs/day01_translation_elf_startup \
	labs/day02_data_model_twos_comp \
	labs/day03_ieee754_and_ast \
	labs/day04_promotions_uac_gdb \
	labs/day05_bitwise_isa_silicon \
	labs/day06_telemetry_capstone \
	labs/day07_rift_foundation

.PHONY: all build test check-drills sanitize valgrind isa mca compdb probe clean \
        check-day01 check-day02 check-day03 check-day04 check-day05 check-day06 check-day07

all: build

build:
	@set -e; \
	for dir in $(LAB_DIRS); do \
		echo "=== [BUILD] $$dir ==="; \
		$(MAKE) --no-print-directory -C $$dir all; \
	done

test: build
	@set -e; \
	for dir in $(LAB_DIRS); do \
		echo "=== [VERIFY] $$dir ==="; \
		$(MAKE) --no-print-directory -C $$dir test; \
	done
	@echo ""
	@echo "[OK] All 7 Day reference labs, ELF/pipeline checks, and drill harnesses verified."

check-drills: build
	@status=0; \
	for dir in $(LAB_DIRS); do \
		echo "=== [STRICT DRILLS] $$dir ==="; \
		$(MAKE) --no-print-directory -C $$dir check-drills || status=1; \
	done; \
	exit $$status

check-day01:
	@$(MAKE) --no-print-directory -C labs/day01_translation_elf_startup check-drills
check-day02:
	@$(MAKE) --no-print-directory -C labs/day02_data_model_twos_comp check-drills
check-day03:
	@$(MAKE) --no-print-directory -C labs/day03_ieee754_and_ast check-drills
check-day04:
	@$(MAKE) --no-print-directory -C labs/day04_promotions_uac_gdb check-drills
check-day05:
	@$(MAKE) --no-print-directory -C labs/day05_bitwise_isa_silicon check-drills
check-day06:
	@$(MAKE) --no-print-directory -C labs/day06_telemetry_capstone check-drills
check-day07:
	@$(MAKE) --no-print-directory -C labs/day07_rift_foundation check-drills

sanitize:
	@set -e; \
	for dir in $(LAB_DIRS); do \
		echo "=== [ASAN+UBSAN] $$dir ==="; \
		$(MAKE) --no-print-directory -C $$dir sanitize; \
	done

valgrind: build
	@set -e; \
	for dir in $(LAB_DIRS); do \
		echo "=== [VALGRIND] $$dir ==="; \
		$(MAKE) --no-print-directory -C $$dir valgrind; \
	done

isa:
	@set -e; \
	for dir in $(LAB_DIRS); do \
		$(MAKE) --no-print-directory -C $$dir isa; \
	done

mca:
	@set -e; \
	for dir in $(LAB_DIRS); do \
		$(MAKE) --no-print-directory -C $$dir mca; \
	done

compdb:
	@python3 scripts/gen_compdb.py

probe:
	@bash scripts/host_silicon_probe.sh

clean:
	@for dir in $(LAB_DIRS); do \
		$(MAKE) --no-print-directory -C $$dir clean; \
	done
	@echo "[CLEAN] Removed all build artifacts across Days 01-07."
