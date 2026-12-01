# RIFT v1 Binary Storage Format Specification (`FORMAT.md`)

All multi-byte integer fields on disk are encoded in **explicit Little-Endian (LSB at lowest file offset)**, independent of host CPU byte order or C `struct` padding.

---

## 1. File Header (`32 Bytes`, File Offset `0..31`)

| Offset | Width | Field | Invariant |
|---:|---:|---|---|
| `0` | `8` | `magic` | Exact ASCII bytes `'R','I','F','T','D','B','0','1'` |
| `8` | `2` | `version` | `uint16_t` LE; must equal `1` |
| `10` | `2` | `header_size` | `uint16_t` LE; must equal `32` |
| `12` | `4` | `flags` | `uint32_t` LE; unknown flags rejected (`0` in v1) |
| `16` | `8` | `created_ns` | `uint64_t` LE; Unix epoch nanoseconds (UTC) |
| `24` | `4` | `reserved` | `uint32_t` LE; must equal `0` |
| `28` | `4` | `header_crc32` | `uint32_t` LE; ISO-HDLC CRC-32 over bytes `0..27` |

---

## 2. Log Record Layout (`32-Byte Header + Payload`)

Each record starts immediately after the preceding valid record (first record starts at file offset `32`).

| Offset | Width | Field | Invariant |
|---:|---:|---|---|
| `0` | `4` | `total_size` | `uint32_t` LE; must equal `32 + key_len + value_len` (checked!) |
| `4` | `1` | `type` | `uint8_t`; `1 = PUT`, `2 = DELETE` (all others rejected) |
| `5` | `3` | `reserved[3]` | `3 x uint8_t`; every byte must equal `0x00` |
| `8` | `8` | `sequence` | `uint64_t` LE; strictly monotonic record sequence number |
| `16` | `4` | `key_len` | `uint32_t` LE; `1 <= key_len <= RIFT_MAX_KEY_LEN` (`0` rejected!) |
| `20` | `4` | `value_len` | `uint32_t` LE; `0 <= value_len <= RIFT_MAX_VAL_LEN`; **`DELETE` requires `0`** |
| `24` | `4` | `payload_crc32` | `uint32_t` LE; CRC-32 over `key[0..key_len-1] || val[0..value_len-1]` |
| `28` | `4` | `record_crc32` | `uint32_t` LE; CRC-32 over `header[0..27] || key || val` |
| `32` | `key_len + value_len` | `payload` | Raw key bytes followed immediately by raw value bytes (no NUL padding) |

---

## 3. CRC-32 Parameter Contract (ISO-HDLC / IEEE 802.3)

- **Reflected Generator Polynomial**: `0xEDB88320` (normal form `0x04C11DB7`)
- **Initial Register Value**: `0xFFFFFFFF`
- **Input / Output Reflection**: Reflected (LSB processed first per byte)
- **Final XOR Value**: `0xFFFFFFFF`
- **Mandatory Test Vectors**:
  - Empty `""` (`0` bytes) $\rightarrow$ `0x00000000`
  - Single ASCII `'A'` (`0x41`) $\rightarrow$ `0xD3D99E8B`
  - Standard ASCII `"123456789"` (`9` bytes) $\rightarrow$ `0xCBF43926`
