#include "crc32.h"

static uint32_t crc32_table[256];
static int table_inited = 0;

static void init_crc32_table(void) {
    uint32_t poly = 0xEDB88320U;
    for (uint32_t i = 0; i < 256; i++) {
        uint32_t crc = i;
        for (int j = 0; j < 8; j++) {
            if (crc & 1) {
                crc = (crc >> 1) ^ poly;
            } else {
                crc >>= 1;
            }
        }
        crc32_table[i] = crc;
    }
    table_inited = 1;
}

uint32_t crc32_init(void) {
    return 0xFFFFFFFFU;
}

uint32_t crc32_update(uint32_t crc, const void* buf, size_t len) {
    if (!table_inited) {
        init_crc32_table();
    }
    const uint8_t* p = (const uint8_t*)buf;
    for (size_t i = 0; i < len; i++) {
        crc = crc32_table[(crc ^ p[i]) & 0xFF] ^ (crc >> 8);
    }
    return crc;
}

uint32_t crc32_final(uint32_t crc) {
    return crc ^ 0xFFFFFFFFU;
}

uint32_t crc32_calculate(const void* buf, size_t len) {
    uint32_t c = crc32_init();
    c = crc32_update(c, buf, len);
    return crc32_final(c);
}
