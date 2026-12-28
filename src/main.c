
#include "stdio.h"
#include "errno.h"
#include "stdlib.h"
#include "string.h"
#include "crc.h"
#include "xor.h"

unsigned char * file_as_bytes(char *fin, unsigned int *len);

unsigned char * file_as_bytes(char *fin, unsigned int *len) {
    unsigned char *buffer = NULL;
    FILE *f = fopen(fin, "rb");

    if (f == NULL) {
        *len = 0;
        fprintf(stderr, "Failed to read: %s\n", fin);

        if (errno != 0) {
            fprintf(stderr, "[ERROR]: %d", errno);
        }
    } else {
        fseek(f, 0, SEEK_END);
        *len = (unsigned int) ftell(f);
        rewind(f);

        buffer = (unsigned char *) malloc(*len * sizeof(unsigned char));

        if (buffer == NULL) {
            *len = 0;
            fprintf(stderr, "Failed to read: %s\n", fin);

            if (errno != 0) {
                fprintf(stderr, "[ERROR]: %d", errno);
            }
        }

        fread(buffer, 1, *len, f);
        fclose(f);
    }

    return buffer;
}

void extract(char *fin) {
    unsigned char recognized = 1;
    unsigned int length = 0;
    unsigned char *firmware = file_as_bytes(fin, &length);

    // TODO check that len is long enough
    if (strncmp((char *) firmware, "SFHI", 4) == 0) {
        printf("[INFO]: Found SFHI header\n");
    } else {
        recognized = 0;
    }

    if (strncmp((char *) (firmware + 0x30), "x5ii", 4) == 0) {
        printf("[INFO]: Detected Model: Fiio X5 II\n");
    } else {
        recognized = 0;
    }

    if (recognized != 0) {
        if (verify_checksum(firmware, length) != 0) {
            printf("[INFO]: Detected valid checksum\n");
        }
    } else {
            fprintf(stderr, "[ERROR]: Unrecognized file\n");
    }

    free(firmware);
}

/*
  Usage:
  extract FILE.fw <- returns SYS.bin
  merge   FILE.fw SYS.bin <- returns SYS.bin encoded into FILE *with updated checksum*
  verify  FILE.fw <- Test the checksum
*/
int main(int argc, char **argv) {

        if (argc < 2) {
            // TODO: usage
            fprintf(stderr, "Usage\n");
            return -1;
        }

        if (strcmp("extract", argv[1]) == 0) {
            extract(argv[2]);
        } else if (strcmp("merge", argv[1]) == 0) {
            // TODO
        } else if (strcmp("verify", argv[1]) == 0) {
            // TODO
        } else {
            fprintf(stderr, "Usage\n");
            return -1;
        }

        return 0;
}
