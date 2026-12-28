
#ifndef CRC_H
#define CRC_H

#include "stdint.h"

uint32_t crc_ccitt32 (uint8_t *data, uint32_t length, uint16_t initial_value, uint16_t final_xor);
uint8_t verify_checksum(uint8_t *data, uint32_t length);

#endif


