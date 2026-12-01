/*
 * rift_crc32.c — GF(2)[x] Reflected ISO-HDLC CRC-32 (Bitwise + 256-Entry Table)
 */

#include "rift_crc32.h"

static uint32_t g_crc32_table[256];
static int g_crc32_table_ready = 0;

static void ensure_crc32_table(void)
{
    uint32_t i;
    unsigned int bit;

    if (g_crc32_table_ready) {
        return;
    }
    for (i = 0U; i < 256U; ++i) {
        uint32_t c = i;
        for (bit = 0U; bit < 8U; ++bit) {
            if ((c & 1U) != 0U) {
                c = (c >> 1U) ^ RIFT_CRC32_POLY;
            } else {
                c >>= 1U;
            }
        }
        g_crc32_table[i] = c;
    }
    g_crc32_table_ready = 1;
}

uint32_t rift_crc32_init(void)
{
    ensure_crc32_table();
    return RIFT_CRC32_INIT;
}

uint32_t rift_crc32_update(uint32_t state, const unsigned char *data, size_t len)
{
    size_t i;

    ensure_crc32_table();
    if (data == NULL || len == 0U) {
        return state;
    }
    for (i = 0U; i < len; ++i) {
        uint32_t idx = (state ^ (uint32_t)data[i]) & 0xFFU;
        state = (state >> 8U) ^ g_crc32_table[idx];
    }
    return state;
}

uint32_t rift_crc32_finalize(uint32_t state)
{
    return state ^ UINT32_C(0xFFFFFFFF);
}

uint32_t rift_crc32_compute(const unsigned char *data, size_t len)
{
    uint32_t st = rift_crc32_init();
    st = rift_crc32_update(st, data, len);
    return rift_crc32_finalize(st);
}

/* Pure bit-by-bit reference directly matching Day 07 Paper Worksheet Trace */
uint32_t rift_crc32_bitwise_ref(const unsigned char *data, size_t len)
{
    uint32_t crc = RIFT_CRC32_INIT;
    size_t i;
    unsigned int bit;

    if (data == NULL && len > 0U) {
        return 0U;
    }
    for (i = 0U; i < len; ++i) {
        crc ^= (uint32_t)data[i];
        for (bit = 0U; bit < 8U; ++bit) {
            uint32_t mask = 0U - (crc & 1U); /* Branchless all-1s if LSB=1, else 0 */
            crc = (crc >> 1U) ^ (RIFT_CRC32_POLY & mask);
        }
    }
    return crc ^ UINT32_C(0xFFFFFFFF);
}
