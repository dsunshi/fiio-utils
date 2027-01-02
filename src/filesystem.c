/* fiio-utils - v0.0.1 - Public Domain - https://github.com/dsunshi/fiio-utils */

#include "filesystem.h"
#include "fiio.h"

static Entry     *create_entry(void);
static FileTable *create_table(uint32_t size);
static void       read_entry(uint8_t *fw, Entry *entry, size_t index);

static Entry *create_entry(void) {
    Entry *e = NULL;

   e = (Entry *) malloc( sizeof(Entry) ); 

   if (e != NULL) {
        e->sector = 0;
        e->size   = 0;
        memset(e->path, 0x00, PATH_SIZE);
   } else {
       // TODO: Could no allocate memory
   }

    return e;
}

static FileTable *create_table(uint32_t size) {
    FileTable *ft = NULL;

    ft = (FileTable *) malloc( sizeof(FileTable) );

    if (ft != NULL) {
        ft->entries = (Entry **) malloc( sizeof(Entry) * size );
        ft->size    = size;

        if (ft->entries != NULL) {
            for (size_t i = 0; i < size; i++) {
                ft->entries[i] = create_entry();
            }
        } else {
            // TODO
        }
    } else {
        // TODO
    }

    return ft;
}

static void read_entry(uint8_t *fw, Entry *entry, size_t index) {
    // TODO: what to check if index is safe?
    char *fw_entry = (char *) (fw + (FILE_TABLE_OFFSET + index * BYTES_PER_FILE));

    strncpy(entry->path,     fw_entry,  PATH_SIZE);
    memcpy(&(entry->sector), fw_entry + PATH_SIZE,  PATH_SECTOR_SIZE);
    memcpy(&(entry->size),   fw_entry + PATH_SIZE + PATH_SECTOR_SIZE, PATH_SIZE_SIZE);

    for (size_t i = 0; i < PATH_SIZE; i++) {
      if (entry->path[i] == '\\') {
          entry->path[i] = '/';
      }
    }

    if (strncmp(entry->path, "sys.bin", PATH_SIZE) == 0) {
      entry->encoded = true;
    } else {
      entry->encoded = false;
    }
}

FileTable *read_file_table(uint8_t *fw, uint32_t length) {
    uint32_t count = 0;
    FileTable *ft  = NULL;

    memcpy(&count, fw + FILE_COUNT_OFFSET, 4);
    /*
       Assumption is that the list of entries is valid,
       however we still sanity check so the code below does not explode.
     */
    if (count > ((length - (FILE_TABLE_OFFSET + 4)) / BYTES_PER_FILE)) {
        fprintf(stderr, "[ERROR]: Parse or file error\n");
        return NULL;
    }

    ft = create_table(count);

    if (ft != NULL) {
        for (uint32_t i = 0; i < count; i++) {
            read_entry(fw, ft->entries[i], i);
        }
    } else {
    }

    return ft;
}

void folder(char *path) {
    int i = PATH_SIZE - 1;
    char folder[PATH_SIZE] = {0x00};
    for (; i >= 0; i--) {
        if (path[i] == '/') { break; }
    }
    if (i <= 0) {
      printf("Directory: .\n");
    } else {
        strncpy(folder, path, i);
        printf("Dircetro: %s\n", folder);
    }
}

void print_FileTable(FileTable *ft) {
    for (uint32_t i = 0; i < ft->size; i++) {
        printf("Path: %s\n", ft->entries[i]->path);
        folder(ft->entries[i]->path);
    }
}

/* struct stat st = {0}; */

/* if (stat("/some/directory", &st) == -1) { */
/*     mkdir("/some/directory", 0700); */
/* } */
// Source - https://stackoverflow.com/a/308712␍
// Posted by Brian R. Bondy, modified by community. See post 'Timeline' for change history␍
// Retrieved 2027-01-02, License - CC BY-SA 4.0␍
/* char str[80]; */
/* strcpy(str, "these "); */
/* strcat(str, "strings "); */
/* strcat(str, "are "); */
/* strcat(str, "concatenated."); */
