# Day 06 Capstone A: 32-Bit Binary Telemetry Header Engine

## 1. Specification

Pack and unpack a compact, hardware/network-style 32-bit packet header in strict ISO C99:

```text
 31            29 28           24 23                12 11                 0
+----------------+---------------+--------------------+--------------------+
| VERSION (3b)   | FLAGS (5b)    | LENGTH (12b)       | SEQUENCE (12b)     |
+----------------+---------------+--------------------+--------------------+
```

| Field | Bit Slice | Width | Valid Range | Max Constant |
| :--- | :---: | :---: | :---: | :--- |
| `version` | `[31:29]` | `3` | `0 .. 7` | `TELEMETRY_VERSION_MAX` (`0x7U`) |
| `flags` | `[28:24]` | `5` | `0 .. 31` | `TELEMETRY_FLAGS_MAX` (`0x1FU`) |
| `length` | `[23:12]` | `12` | `0 .. 4095` | `TELEMETRY_LENGTH_MAX` (`0xFFFU`) |
| `sequence` | `[11:0]` | `12` | `0 .. 4095` | `TELEMETRY_SEQUENCE_MAX` (`0xFFFU`) |

---

## 2. Implementation Workflow

1. Complete **Part A** of [day06_capstone_rift_paper.md](../../worksheets/day06_capstone_rift_paper.md) before touching `src/telemetry.c`.
2. Open `include/telemetry.h` and `src/telemetry.c`.
3. Implement `telemetry_pack` (Drill 6.1) and `telemetry_unpack` + single-field extractors (Drill 6.2).
   - Reject `NULL` pointers.
   - Reject any out-of-range field (`> MAX`) **without modifying `*out_raw`** and **never silently truncating**.
   - Avoid signed shifts and undefined shift counts.
4. Run full verification:
   ```bash
   make check-drills
   make sanitize
   make valgrind
   make isa
   make mca
   ```
5. Inspect your generated machine code across architectures:
   ```bash
   ../../scripts/isa_compare.sh src/telemetry.c telemetry_pack
   ```
   Observe how AArch64 chains **`bfi` (Bitfield Insert)** instructions while x86-64 combines shifts with `orl` / `leal`!
