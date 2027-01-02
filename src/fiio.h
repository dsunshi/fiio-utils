/* fiio-utils - v0.0.1 - Public Domain - https://github.com/dsunshi/fiio-utils */

#ifndef FIIO_H
#define FIIO_H

#include "errno.h"
#include "inttypes.h"
#include "stdbool.h"
#include "stdint.h"
#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "string.h"

#define FILE_COUNT_OFFSET  (0x001C)
#define FILE_TABLE_OFFSET  (0x0800)
#define BYTES_PER_FILE     (64)
#define PATH_SIZE          (56)
#define SECTOR_SIZE        (512)

/* Size in bytes */
#define PATH_SECTOR_SIZE   (4)
#define PATH_SIZE_SIZE     (4)
#define CHECKSUM_SIZE      (4)

#endif


