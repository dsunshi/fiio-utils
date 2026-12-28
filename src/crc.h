
#ifndef CRC_H
#define CRC_H

#include "stdint.h"
#include "string.h"
#include "stdbool.h"

uint32_t crc_ccitt32 (uint8_t *data, uint32_t length, uint32_t initial_value, uint32_t final_xor);
bool verify_checksum(uint8_t *data, uint32_t length);

#endif


