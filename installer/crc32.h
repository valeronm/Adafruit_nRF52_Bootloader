#ifndef INSTALLER_CRC32_H
#define INSTALLER_CRC32_H

#include <stddef.h>
#include <stdint.h>

// Same CRC-32 as zlib.crc32, with the running value passed in and returned.
uint32_t crc32_update(uint32_t crc, const uint8_t *data, size_t len);

#endif
