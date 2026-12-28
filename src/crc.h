
#ifndef CRC_H
#define CRC_H

unsigned int crc_ccitt32 (unsigned char *data, unsigned int length, unsigned short initial_value, unsigned short final_xor);
unsigned char verify_checksum(unsigned char *data, unsigned int length);

#endif


