/* fiio-utils - v0.0.1 - Public Domain - https://github.com/dsunshi/fiio-utils */

#include "filesystem.h"
#include "crc.h"
#include "fiio.h"
#include "mkdir_p.h"
#include <stdint.h>

static Entry *create_entry(void);
static FileTable *create_table(uint32_t size);
static void read_entry(uint8_t *fw, uint32_t length, Entry *entry, size_t index);
static uint8_t *file_as_bytes(char *fin, uint32_t *len);

static uint8_t *file_as_bytes(char *fin, uint32_t *len) {
    uint8_t *buffer = NULL;
    FILE *f = fopen(fin, "rb");
    int result = EOF;

    if (f == NULL) {
        *len = 0;
        fprintf(stderr, "[ERROR]: Failed to open %s for reading!\n", fin);

        if (errno != 0) {
            fprintf(stderr, "[ERRNO]: %s\n", strerror(errno));
        }
    } else {
        result = fseek(f, 0, SEEK_END);

        if (result == 0) {
            long tell = ftell(f);
            if (tell > 0) {
                *len = (uint32_t)tell;
                rewind(f);
            } else {
                result = EOF;
            }
        }

        if (result != 0) {
            fprintf(stderr, "[ERROR]: Failed to read file: %s!\n", fin);
        } else {
            buffer = (uint8_t *)malloc(*len * sizeof(uint8_t));

            if (buffer == NULL) {
                *len = 0;
                fprintf(stderr,
                        "[ERROR]: Failed to allocate memory while trying to "
                        "read: %s\n",
                        fin);

                if (errno != 0) {
                    fprintf(stderr, "[ERRNO]: %s\n", strerror(errno));
                }
            }

            size_t read = fread(buffer, 1, *len, f);
            if (read != *len) {
                fprintf(stderr,
                        "[ERROR]: The number of bytes read does not match the file "
                        "size of %s!\n",
                        fin);
                *len = 0;
                free(buffer);
                buffer = NULL;
            }

            fclose(f);
        }
    }

    return buffer;
}

static Entry *create_entry(void) {
    Entry *e = NULL;

    e = (Entry *)malloc(sizeof(Entry));

    if (e != NULL) {
        e->sector = 0;
        e->size = 0;
        memset(e->path, 0x00, PATH_SIZE);
    } else {
        fprintf(stderr, "[ERROR]: Failed to allocate memory for create_entry!\n");
    }

    return e;
}

static FileTable *create_table(uint32_t size) {
    FileTable *ft = NULL;

    ft = (FileTable *)malloc(sizeof(FileTable));

    if (ft != NULL) {
        ft->entries = (Entry **)malloc(sizeof(Entry) * size);
        ft->size = size;

        if (ft->entries != NULL) {
            for (size_t i = 0; i < size; i++) {
                ft->entries[i] = create_entry();
            }
        } else {
            fprintf(stderr, "[ERROR]: Failed to allocate memory entries in "
                            "create_table!\n");
            ft->size = 0;
        }
    } else {
        fprintf(stderr, "[ERROR]: Failed to allocate memory for create_table!\n");
        ft->size = 0;
    }

    return ft;
}

static void read_entry(uint8_t *fw, uint32_t length, Entry *entry, size_t index) {
    // TODO: what to check if index is safe?
    char *fw_entry = (char *)(fw + (FILE_TABLE_OFFSET + index * BYTES_PER_FILE));
    uint32_t offset;

    strncpy(entry->path, fw_entry, PATH_SIZE);
    memcpy(&(entry->sector), fw_entry + PATH_SIZE, PATH_SECTOR_SIZE);
    memcpy(&(entry->size), fw_entry + PATH_SIZE + PATH_SECTOR_SIZE, PATH_SIZE_SIZE);

    offset = ((uint64_t)entry->sector) * SECTOR_SIZE;

    if ((offset + entry->size) > (length - 4)) {
        fprintf(stderr, "[ERROR]: Failed internal assertion that file to extract "
                        "is smaller that the .fw file\n");
        fprintf(stderr, "[ERROR]: Skipping: %s\n", entry->path);
        return;
    }

    /* Fix the path slash */
    for (size_t i = 0; i < PATH_SIZE; i++) {
        if (entry->path[i] == '\\') {
            entry->path[i] = '/';
        }
    }

    /* Mark sys.bin as the sole encoded item */
    if (strncmp(entry->path, "sys.bin", PATH_SIZE) == 0) {
        entry->encoded = true;
    } else {
        entry->encoded = false;
    }
}

FileTable *read_file_table(uint8_t *fw, uint32_t length) {
    uint32_t count = 0;
    FileTable *ft = NULL;

    memcpy(&count, fw + FILE_COUNT_OFFSET, 4);
    /*
       Assumption is that the list of entries is valid,
       however we still sanity check so the code below does not explode.
     */
    if (count > ((length - (FILE_TABLE_OFFSET + 4)) / BYTES_PER_FILE)) {
        fprintf(stderr, "[ERROR]: Failed internal assertion that the .fw file is "
                        "big enough for it's own contents.\n");
        fprintf(stderr, "[ERROR]: Count from .fw: %d\n", count);
        fprintf(stderr, "[ERROR]: Expected max:   %d\n", ((length - (FILE_TABLE_OFFSET + 4)) / BYTES_PER_FILE));
        return NULL;
    }

    ft = create_table(count);

    if (ft != NULL) {
        for (uint32_t i = 0; i < count; i++) {
            read_entry(fw, length, ft->entries[i], i);
        }
    } else {
        /* create_table reports the error, so no need to repeat ourselves */
    }

    return ft;
}

static void basepath(char *path, char *folder) {
    size_t length = strlen(path);
    int index = (int)(length - 1);

    for (; index >= 0; index--) {
        if (path[index] == '/') {
            strncpy(folder, path, (size_t)index);
            folder[index] = 0x00;
            return;
        }
    }

    strncpy(folder, ".", 2);
}

void write_entry(uint8_t *firmware, Entry *entry, char *base) {
    FILE *f;
    size_t base_len = strlen(base);
    uint32_t offset = ((uint64_t)entry->sector) * SECTOR_SIZE;
    uint8_t *fout = (firmware + offset);
    uint8_t *buffer = (uint8_t *)malloc(entry->size * sizeof(uint8_t));
    char *full_path = (char *)malloc(sizeof(char) * (base_len + PATH_SIZE + 1));
    char *folder_path = (char *)malloc(sizeof(char) * (base_len + PATH_SIZE + 1));

    if ((full_path == NULL) || (folder_path == NULL) || (buffer == NULL)) {
        fprintf(stderr, "[ERROR]: Failed to allocate memory for write_entry!\n");
        return;
    }

    strncpy(full_path, base, base_len);
    strcat(full_path, "/");
    strcat(full_path, entry->path);

    basepath(full_path, folder_path);

    mkdir_p(folder_path);

    f = fopen(full_path, "wb");
    if (f == NULL) {
        fprintf(stderr, "[ERROR]: Failed to open '%s' for writing\n", full_path);
        fprintf(stderr, "[ERRNO]: %s\n", strerror(errno));
        return;
    }

    if (entry->encoded != false) {
        xor(fout, buffer, entry->size);
    } else {
        memcpy(buffer, fout, entry->size);
    }

    size_t written = fwrite(buffer, 1, entry->size, f);
    int closed = fclose(f);

    if ((written == entry->size) && (closed == 0)) {
        /* Everything was okay */
    } else {
        fprintf(stderr, "[ERROR]: Failed to write %s\n", full_path);
        fprintf(stderr, "[ERRNO]: %s\n", strerror(errno));
    }

    free(buffer);
    free(full_path);
    free(folder_path);
}

int unpack(char *fin, char *path) {
    uint32_t length = 0;
    uint8_t *firmware = file_as_bytes(fin, &length);

    if ((firmware == NULL) || (length == 0) || (length < (FILE_TABLE_OFFSET + 4))) {
        fprintf(stderr, "[ERROR]: Failed to open file: %s\n", fin);
        fprintf(stderr, "[ERRNO]: %s\n", strerror(errno));
        return -1;
    }

    if (strncmp((char *)firmware, "SFHI", 4) == 0) {
        printf("[INFO]: Found SFHI header\n");
    } else {
        printf("[WARN]: Found UNKNOWN header!\n");
        return -1;
    }

    if (strncmp((char *)(firmware + 0x30), "x5ii", 4) == 0) {
        printf("[INFO]: Detected Model: Fiio X5 II\n");
    } else {
        printf("[WARN]: Found UNKNOWN model!\n");
        return -1;
    }

    if (verify_checksum(firmware, length) != false) {
        uint32_t checksum = get_checksum(firmware, length);
        printf("[INFO]: Detected valid checksum: 0x%04" PRIX32 "\n", checksum);
    } else {
        fprintf(stderr, "[ERROR]: Invalid checksum\n");
        return -1;
    }

    FileTable *ft = read_file_table(firmware, length);

    for (uint32_t i = 0; i < ft->size; i++) {
        write_entry(firmware, ft->entries[i], path);
    }

    return 0;
}
