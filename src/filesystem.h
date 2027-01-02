/* fiio-utils - v0.0.1 - Public Domain - https://github.com/dsunshi/fiio-utils */

#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include "fiio.h"
#include "xor.h"
#include "sys/types.h"
#include "sys/stat.h"
#include "unistd.h"

typedef struct {
    char     path[PATH_SIZE];
    uint32_t sector;
    uint32_t size;
    bool     encoded;
} Entry;

typedef struct {
    Entry **entries;
    uint32_t size;
} FileTable;

void print_FileTable(FileTable *ft);
FileTable *read_file_table(uint8_t *fw, uint32_t length);

#endif


