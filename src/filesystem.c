/* fiio-utils - v0.0.1 - Public Domain - https://github.com/dsunshi/fiio-utils
 */

#include "filesystem.h"
#include "fiio.h"
#include <stdint.h>

static Entry *create_entry(void);
static FileTable *create_table(uint32_t size);
static void read_entry(uint8_t *fw, Entry *entry, size_t index);

static Entry *create_entry(void) {
  Entry *e = NULL;

  e = (Entry *)malloc(sizeof(Entry));

  if (e != NULL) {
    e->sector = 0;
    e->size = 0;
    memset(e->path, 0x00, PATH_SIZE);
  } else {
    // TODO: Could no allocate memory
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
      // TODO
    }
  } else {
    // TODO
  }

  return ft;
}

static void read_entry(uint8_t *fw, Entry *entry, size_t index) {
  // TODO: what to check if index is safe?
  char *fw_entry = (char *)(fw + (FILE_TABLE_OFFSET + index * BYTES_PER_FILE));
  uint32_t offset;

  strncpy(entry->path, fw_entry, PATH_SIZE);
  memcpy(&(entry->sector), fw_entry + PATH_SIZE, PATH_SECTOR_SIZE);
  memcpy(&(entry->size), fw_entry + PATH_SIZE + PATH_SECTOR_SIZE,
         PATH_SIZE_SIZE);

  offset = ((uint64_t)entry->sector) * SECTOR_SIZE;

  if ((offset + entry->size) > (entry->size - 4)) {
    fprintf(stderr, "[ERROR]: Failed to read: %s\n", entry->path);
    return;
  }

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
  FileTable *ft = NULL;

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

static void basepath(char *path, char *folder) {
  size_t length = strlen(path);
  int index = (int) (length - 1);

  for (; index >= 0; index--) {
    if (path[index] == '/') {
      break;
    }
  }

  if (index == 0) {
    strncpy(folder, ".", 2);
  } else {
      strncpy(folder, path, (size_t) index);
  }
}

void write_entry(uint8_t *firmware, Entry *entry, char *base) {
  size_t base_len = strlen(base);
  uint32_t offset = ((uint64_t)entry->sector) * SECTOR_SIZE;

  char *full_path = (char *)malloc(sizeof(char) * (base_len + PATH_SIZE));
  char *folder_path = (char *)malloc(sizeof(char) * (base_len + PATH_SIZE));

  struct stat st = {0};

  strncpy(full_path, base, base_len);
  strcat(full_path, entry->path);

  basepath(full_path, folder_path);

  if (stat(folder_path, &st) == -1) {
    mkdir(folder_path, 0755);
  }

  uint8_t *fout = (firmware + offset);
  uint8_t *buffer = (uint8_t *)malloc(entry->size * sizeof(uint8_t));

  if (buffer == NULL) {
    return;
  }

  FILE *f;
  f = fopen(full_path, "wb");
  if (f == NULL) {
    fprintf(stderr, "[ERROR]: Failed to open sys.bin for writing\n");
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
        fprintf(stderr, "[ERROR]: Failed to write sys.bin\n");
    }

    free(buffer);
}

