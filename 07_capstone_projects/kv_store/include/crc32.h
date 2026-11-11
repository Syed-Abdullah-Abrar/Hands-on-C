#ifndef CRC32_H
#define CRC32_H

#include <stddef.h>
#include <stdint.h>

uint32_t crc32_init(void);
uint32_t crc32_update(uint32_t crc, const void* buf, size_t len);
uint32_t crc32_final(uint32_t crc);
uint32_t crc32_calculate(const void* buf, size_t len);

#endif /* CRC32_H */
