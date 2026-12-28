
#include "stdio.h"
#include "crc.h"

int main(int argc, char **args) {
        (void) argc;
        (void) args;

        unsigned char data[4] = {0x01, 0x00, 0x06, 0x81};
    
        printf("CRC: 0x%08X\n", crc_ccitt32(data, 4, 0x00, 0x00));
        return 0;
}
