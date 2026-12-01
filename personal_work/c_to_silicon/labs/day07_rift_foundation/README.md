# Day 07 Capstone B: RIFT Storage Foundation (Milestones 0–2)

## 1. Mission

Complete the **pure ISO C99 algorithmic and binary-format core** of **RIFT (Reliable Indexed File Transactions)** before advancing to Modules 02–07 (hash tables, arenas, and POSIX `fsync`/`rename` I/O):

1. **Specification**: Study [FORMAT.md](FORMAT.md) and complete **Part B** of [day06_capstone_rift_paper.md](../../worksheets/day06_capstone_rift_paper.md).
2. **Audit Production Reference Modules**:
   - `src/rift_checked_math.c`: Overflow-free `size_t` / `uint32_t` bounds & record-size validation.
   - `src/rift_endian.c`: Alignment-safe, host-endian-independent `u16`/`u32`/`u64` little-endian codec.
   - `src/rift_crc32.c`: Streaming & bitwise ISO-HDLC CRC-32 (`"123456789"` $\rightarrow$ `0xCBF43926`, `'A'` $\rightarrow$ `0xD3D99E8B`) requiring **zero dynamic memory allocation**.
3. **Prove Endian-Independence Across Little- & Big-Endian ARM64**:
   ```bash
   make all && make isa && make test
   cat build/isa/rift_endian_aarch64-linux-gnu.s
   cat build/isa/rift_endian_aarch64_be-linux-gnu.s
   ```
   Observe that on Little-Endian `aarch64`, Clang fuses `rift_load_u32_le`'s 4 byte shifts into an unaligned load `ldr w0, [x0]`, whereas on Big-Endian `aarch64_be`, Clang emits `ldr w8, [x0]` + **`rev w0, w8`** automatically—from the **exact same portable C99 byte array code**!
4. **Hands-On Student Capstone Drills (`src/ex07_record_header.c`)**:
   - **Drill 7.1 (`rift_record_header_encode`)**: Validate fields, compute checked `total_size = 32 + key_len + value_len`, stream `payload_crc32` and `record_crc32` without heap allocation, and serialize the 32-byte RIFT Record Header.
   - **Drill 7.2 (`rift_record_header_validate`)**: Parse and validate an untrusted 32-byte header + payload slice against integer-overflow attacks, reserved-byte violations, invalid types, `DELETE` nonzero values, truncated buffers, and single-bit CRC corruptions.

Verify with:
```bash
make check-drills && make sanitize && make valgrind
```
