/*
 * ref_object_bytes.c — LP64 Data Model, C99 Alignment Probes & Byte Ordering
 */

#include "c99_flightcheck.h"
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>

/*
 * Portable ISO C99 alignment probe: declare file-scope probe structs first,
 * because defining a new struct type *inside* `offsetof(...)` is diagnosed by
 * Clang 21 under `-std=c99 -pedantic` as a C23 extension (`-Wc23-extensions`)!
 */
struct align_probe_short { char pad; short member; };
struct align_probe_int   { char pad; int member; };
struct align_probe_long  { char pad; long member; };
struct align_probe_ptr   { char pad; void *member; };

static void dump_object_bytes(const char *label, const void *obj, size_t n)
{
    const unsigned char *bytes = (const unsigned char *)obj;
    size_t i;

    printf("  %-22s : [", label);
    for (i = 0U; i < n; ++i) {
        printf("%02X%s", (unsigned int)bytes[i], (i + 1U < n) ? " " : "");
    }
    printf("]\n");
}

int main(void)
{
    uint32_t u32 = UINT32_C(0x12345678);
    int32_t neg5 = -5;
    uint16_t probe = UINT16_C(0x0001);
    int is_le = (*((const unsigned char *)&probe) == 0x01U);

    printf("[DATA MODEL] CHAR_BIT=%d | Endianness=%s | plain char=%s\n",
           CHAR_BIT,
           is_le ? "Little-Endian" : "Big-Endian",
           (CHAR_MIN < 0) ? "SIGNED" : "UNSIGNED");

    printf("  sizeof/align: short=%zu/%zu int=%zu/%zu long=%zu/%zu ptr=%zu/%zu\n",
           sizeof(short), offsetof(struct align_probe_short, member),
           sizeof(int), offsetof(struct align_probe_int, member),
           sizeof(long), offsetof(struct align_probe_long, member),
           sizeof(void *), offsetof(struct align_probe_ptr, member));

    dump_object_bytes("uint32_t 0x12345678", &u32, sizeof(u32));
    dump_object_bytes("int32_t  -5", &neg5, sizeof(neg5));

    return is_le ? 0 : 1;
}
