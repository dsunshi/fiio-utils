
#include "stdio.h"
#include "errno.h"
#include "stdlib.h"
#include "string.h"
#include "crc.h"
#include "xor.h"

#define FILE_COUNT_OFFSET  (0x001C)
#define FILE_TABLE_OFFSET  (0x0800)
#define BYTES_PER_FILE     (64)
#define PATH_SIZE          (56)
#define SECTOR_SIZE        (512)

char filename[PATH_SIZE];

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

/*
Known Fiio X5 II values:

| Version | Checksum   |
|---------|------------|
| 1.2     | 0x22570A12 |
| 2.0     | 0xCBD79C9A |
| 2.1     | 0xFD759C32 |
*/
void extract(char *fin) {
    unsigned char recognized = 1;
    unsigned int length = 0;
    unsigned char *firmware = file_as_bytes(fin, &length);
    unsigned int num_files = 0;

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
        } else {
            fprintf(stderr, "[ERROR]: Invalid checksum\n");
            recognized = 0;
        }
    } else {
       fprintf(stderr, "[ERROR]: Unrecognized file\n");
       recognized = 0;
    }

    memcpy(&num_files, firmware + FILE_COUNT_OFFSET, 4);
    
    for (unsigned int i = 0; i < num_files; i++) {
        char *entry = (char *) (firmware + (FILE_TABLE_OFFSET + i * BYTES_PER_FILE));
        unsigned int sector = 0;
        unsigned int size   = 0;

        strncpy(filename, entry, PATH_SIZE);
        memcpy(&sector,   entry + PATH_SIZE,     4);
        memcpy(&size,     entry + PATH_SIZE + 4, 4);

        if (strncmp(filename, "sys.bin", strlen("sys.bin")) == 0) {
            unsigned char *sysbin = (firmware + (sector * SECTOR_SIZE));
            unsigned char *buffer = (unsigned char *) malloc(size * sizeof(unsigned char));

            printf("[INFO]: Found sys.bin\n");
            printf("[INFO]: Sector: 0x%04X\n", sector);
            printf("[INFO]: Size:   0x%04X\n", size);
            
            xor(sysbin, buffer, size);
            FILE *fout;
            fout = fopen("sys.bin","wb");
            fwrite(buffer, size, 1, fout);
            fclose(fout);
        }
    }
   
}

/*
| Offset       | Contents                                           |
|--------------|----------------------------------------------------|
| 0x000        | 'SFHI'                                             |
| 0x01c        | Number of files (4 bytes)                          |
| 0x030        | Model, e.g. 'x5ii'                                 |
| 0x800        | File table: 64 bytes per file                      |
| ...          | File data; each file starts on a 512-byte boundary |
| Last 4 bytes | Checksum                                           |
*/

/* | Offset | Size | Contents | */
/* |---|---|---| */
/* | `0x00` | 56 | File name and path, padded with zeros, using `\` between folders | */
/* | `0x38` | 4 | Start position in 512-byte sectors | */
/* | `0x3c` | 4 | Size in bytes | */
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
