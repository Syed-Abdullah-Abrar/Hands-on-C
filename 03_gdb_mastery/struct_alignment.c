/*
 * struct_alignment.c - Demonstration of struct padding traps & alignment constraints.
 *
 * Concepts tested:
 * - Natural alignment requirements under System V AMD64 ABI.
 * - Struct member offsets, padding holes, and total struct sizing.
 * - Deserialization bug caused by casting packed byte buffers to aligned structs.
 * - Memory dumping (x/16xb) and offset analysis in GDB.
 *
 * Strict C99 compliance: -std=c99 -Wall -Wextra -Werror -pedantic
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>

/*
 * Struct Layout on x86_64:
 * - version:   1 byte at offset 0
 * - [padding]: 3 bytes at offset 1..3
 * - sequence:  4 bytes at offset 4..7
 * - checksum:  2 bytes at offset 8..9
 * - [padding]: 2 bytes at offset 10..11 (trailing padding for 4-byte struct alignment)
 * Total sizeof = 12 bytes (NOT 1 + 4 + 2 = 7 bytes!)
 */
struct NetworkHeader {
    uint8_t  version;
    uint32_t sequence;
    uint16_t checksum;
};

/* Function prototypes */
static void inspect_struct_layout(void);
static void buggy_deserialize_stream(const uint8_t *raw_wire_data);

static void inspect_struct_layout(void)
{
    printf("[ABI] sizeof(struct NetworkHeader) = %zu bytes\n",
           sizeof(struct NetworkHeader));
    printf("[ABI] offsetof(version)  = %zu\n",
           (size_t)&(((struct NetworkHeader *)0)->version));
    printf("[ABI] offsetof(sequence) = %zu\n",
           (size_t)&(((struct NetworkHeader *)0)->sequence));
    printf("[ABI] offsetof(checksum) = %zu\n",
           (size_t)&(((struct NetworkHeader *)0)->checksum));
}

static void buggy_deserialize_stream(const uint8_t *raw_wire_data)
{
    /*
     * Bug: The wire format is packed (7 bytes: 1 byte version, 4 bytes seq, 2 bytes sum).
     * Casting the byte pointer directly to `struct NetworkHeader *` misaligns
     * the fields due to the 3-byte padding hole between version and sequence!
     *
     * In GDB, examining the memory of the struct reveals reading wrong byte slices.
     */
    const struct NetworkHeader *hdr = (const struct NetworkHeader *)raw_wire_data;

    printf("[Wire] Received raw packed stream.\n");
    printf("[Wire] Interpreted version:  0x%02X (expected 0x01)\n", hdr->version);
    printf("[Wire] Interpreted sequence: 0x%08X (CORRUPTED due to padding offset!)\n", hdr->sequence);
    printf("[Wire] Interpreted checksum: 0x%04X (CORRUPTED due to offset drift!)\n", hdr->checksum);
}

int main(void)
{
    /* Packed wire data: version=0x01, sequence=0x11223344 (little endian), checksum=0xAABB */
    const uint8_t wire_packet[7] = {
        0x01,                    /* version */
        0x44, 0x33, 0x22, 0x11,  /* sequence (little endian) */
        0xBB, 0xAA               /* checksum (little endian) */
    };

    printf("[Main] Analyzing struct layout vs raw wire layout...\n");
    inspect_struct_layout();

    printf("[Main] Executing buggy direct-cast deserialization...\n");
    buggy_deserialize_stream(wire_packet);

    return 0;
}
