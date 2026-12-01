# Day 06 & Day 07 Paper Gauntlet: Telemetry Bit-Packing & RIFT Binary Format / CRC32

**Rule:** Complete Part A before Day 06 coding and Part B before Day 07 coding.

---

## Part A: Day 06 — 32-Bit Binary Telemetry Header Derivation

Packet layout (`uint32_t`, MSB bit 31 to LSB bit 0):
```text
 31            29 28           24 23                12 11                 0
+----------------+---------------+--------------------+--------------------+
| VERSION (3b)   | FLAGS (5b)    | LENGTH (12b)       | SEQUENCE (12b)     |
+----------------+---------------+--------------------+--------------------+
```

1. Derive exact hex constants (`UINT32_C(...)`) for:
   - `VERSION_SHIFT`  = ____, `VERSION_MAX`  = ____, `VERSION_RAW_MASK`  = `0x________`
   - `FLAGS_SHIFT`    = ____, `FLAGS_MAX`    = ____, `FLAGS_RAW_MASK`    = `0x________`
   - `LENGTH_SHIFT`   = ____, `LENGTH_MAX`   = ____, `LENGTH_RAW_MASK`   = `0x________`
   - `SEQUENCE_SHIFT` = ____, `SEQUENCE_MAX` = ____, `SEQUENCE_RAW_MASK` = `0x________`

2. Hand-encode `(version = 5, flags = 0x1A, length = 1025, sequence = 4095)` into a single 32-bit hex word `0x________`, then write the 4 bytes emitted by `store_u32_le`:
   - `uint32_t` hex word: `0x________`
   - Little-endian bytes `[0..3]`: `__ __ __ __`

---

## Part B: Day 07 — RIFT Record Header, Overflow Proof & Manual CRC32(`'A'`)

### 1. Manual 8-Bit Reflected CRC32 Trace of ASCII `'A'` (`0x41`)
Parameters (ISO-HDLC / Ethernet / ZIP):
- Initial state: `crc = 0xFFFFFFFF`
- Reflected polynomial: `P = 0xEDB88320`
- Step 0: `crc ^= 0x00000041` $\implies$ `crc_0 = 0x________`
- Execute all 8 bit iterations (`i = 0..7`: if `crc & 1` then `crc = (crc >> 1) ^ 0xEDB88320` else `crc = (crc >> 1)`):
  - After bit 0: `0x________`
  - After bit 1: `0x________`
  - After bit 2: `0x________`
  - After bit 3: `0x________`
  - After bit 4: `0x________`
  - After bit 5: `0x________`
  - After bit 6: `0x________`
  - After bit 7: `0x________`
- Final XOR (`crc ^ 0xFFFFFFFF`): **`0x________`** *(Verify against `test_rift_m2`!)*

### 2. RIFT PUT Record Byte Map (`key = "cat"`, `value = "blue"`, `seq = 1`)
Using `labs/day07_rift_foundation/FORMAT.md`, write every byte offset `0..38` (`32-byte` header + `3-byte` key + `4-byte` value = `39` bytes total) in little-endian hex:
- `0..3`   (`total_size` = 39): `__ __ __ __`
- `4`      (`type` = 1 PUT)   : `__`
- `5..7`   (`reserved` = 0)   : `00 00 00`
- `8..15`  (`sequence` = 1)   : `__ __ __ __ __ __ __ __`
- `16..19` (`key_len` = 3)    : `__ __ __ __`
- `20..23` (`value_len` = 4)  : `__ __ __ __`
- `24..27` (`payload_crc32`)  : *(CRC over `"catblue"`)*
- `28..31` (`record_crc32`)   : *(CRC over bytes `0..27` || `"catblue"`)*
- `32..38` (`payload`)        : `63 61 74 62 6c 75 65`

### 3. Checked-Arithmetic Adversarial Proof
Suppose a corrupted file header claims `key_len = 0xFFFFFFF0U` (`4,294,967,280`) and `value_len = 0x00000020U` (`32`).
- What does naive 32-bit `uint32_t total = 32U + key_len + value_len;` compute? **`0x________`** (`____` bytes!)
- Explain the heap buffer-overflow vulnerability if the parser allocates `malloc(total)` and then copies `key_len` bytes, and prove why `checked_record_size` rejects this input before touching memory:
