
#include "stdio.h"
#include "stdint.h"
#include "inttypes.h"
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

uint8_t * file_as_bytes(char *fin, uint32_t *len);

uint8_t * file_as_bytes(char *fin, uint32_t *len) {
    uint8_t *buffer = NULL;
    FILE *f = fopen(fin, "rb");
    int result = EOF;

    if (f == NULL) {
        *len = 0;
        fprintf(stderr, "Failed to read: %s\n", fin);

        if (errno != 0) {
            fprintf(stderr, "[ERROR]: %d\n", errno);
        }
    } else {
        result = fseek(f, 0, SEEK_END);

        if (result == 0) {
            long tell = ftell(f);
            if (tell > 0 ) {
                *len = (uint32_t) tell;
                rewind(f);
            } else {
                result = EOF;
            }
        }

        if (result != 0) {
            fprintf(stderr, "Failed to read: %s\n", fin);
        } else {
            buffer = (uint8_t *) malloc(*len * sizeof(uint8_t));

            if (buffer == NULL) {
                *len = 0;
                fprintf(stderr, "Failed to read: %s\n", fin);

                if (errno != 0) {
                    fprintf(stderr, "[ERROR]: %d\n", errno);
                }
            }

            size_t read = fread(buffer, 1, *len, f);
            if (read != *len) {
                    fprintf(stderr, "[ERROR]: Failed to read file\n");
                    *len = 0;
                    free(buffer);
                    buffer = NULL;
            }

            fclose(f);
        }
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
int extract(char *fin) {
    uint32_t length = 0;
    uint8_t *firmware = file_as_bytes(fin, &length);
    uint32_t num_files = 0;
    bool found_bin = false;

    if ((firmware == NULL) || (length == 0) || (length < (FILE_TABLE_OFFSET + 4))) {
        fprintf(stderr, "[ERROR]: Failed to open file: %s\n", fin);
        return -1;
    }

    if (strncmp((char *) firmware, "SFHI", 4) == 0) {
        printf("[INFO]: Found SFHI header\n");
    } else {
        return -1;
    }

    if (strncmp((char *) (firmware + 0x30), "x5ii", 4) == 0) {
        printf("[INFO]: Detected Model: Fiio X5 II\n");
    } else {
        return -1;
    }

    if (verify_checksum(firmware, length) != false) {
        printf("[INFO]: Detected valid checksum\n");
    } else {
        fprintf(stderr, "[ERROR]: Invalid checksum\n");
        return -1;
    }

    memcpy(&num_files, firmware + FILE_COUNT_OFFSET, 4);

    /* Assumption is that the list of entries is valid,
       however we sanity check so the code below does not explode.
     */
    if (num_files > ((length - (FILE_TABLE_OFFSET + 4)) / BYTES_PER_FILE)) {
        fprintf(stderr, "[ERROR]: Parse or file error\n");
        return -1;
    }

    for (uint32_t i = 0; i < num_files; i++) {
        char *entry = (char *) (firmware + (FILE_TABLE_OFFSET + i * BYTES_PER_FILE));
        uint32_t sector = 0;
        uint32_t size   = 0;

        strncpy(filename, entry, PATH_SIZE);
        memcpy(&sector,   entry + PATH_SIZE,     4);
        memcpy(&size,     entry + PATH_SIZE + 4, 4);

        if (strncmp(filename, "sys.bin", PATH_SIZE) == 0) {
            uint64_t offset = ((uint64_t) sector) * SECTOR_SIZE;
            if ((offset + size) > (length - 4)) {
                fprintf(stderr, "[ERROR]: Failed to read sys.bin\n");
                return -1;
            }

            uint8_t *sysbin = (firmware + offset);
            uint8_t *buffer = (uint8_t *) malloc(size * sizeof(uint8_t));

            if (buffer == NULL) {
                return -1;
            }

            FILE *fout;
            fout = fopen("sys.bin","wb");
            if (fout == NULL) {
                fprintf(stderr, "[ERROR]: Failed to open sys.bin for writing\n");
                return -1;
            }

            printf("[INFO]: Found sys.bin\n");
            printf("[INFO]: Sector: 0x%04" PRIX32 "\n", sector);
            printf("[INFO]: Size:   0x%04" PRIX32 "\n", size);

            xor(sysbin, buffer, size);
            size_t written = fwrite(buffer, 1, size, fout);
            int closed = fclose(fout);

            if ((written == size) && (closed == 0)) {
                found_bin = true;
            } else {
                fprintf(stderr, "[ERROR]: Failed to write sys.bin\n");
            }

            free(buffer);
        }
    }

    free(firmware);

    if (found_bin != false) {
        return 0;
    } else {
        return -1;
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
            if (argc == 3) {
                return extract(argv[2]);
            } else {
                fprintf(stderr, "Usage\n");
                return -1;
            }
        } else if (strcmp("merge", argv[1]) == 0) {
            fprintf(stderr, "Not implemented yet\n");
            return -1;
        } else if (strcmp("verify", argv[1]) == 0) {
            fprintf(stderr, "Not implemented yet\n");
            return -1;
        } else {
            fprintf(stderr, "Usage\n");
            return -1;
        }

        return 0;
}
