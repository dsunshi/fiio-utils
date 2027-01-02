/* fiio-utils - v0.0.1 - Public Domain - https://github.com/dsunshi/fiio-utils */

#include "crc.h"
#include "xor.h"
#include "fiio.h"
#include "filesystem.h"

/*
  Usage:
  unpack FILE.fw OUT <- Extracts all .fw contents into OUT directory
*/
int main(int argc, char **argv) {

        if (argc < 2) {
            // TODO: usage
            fprintf(stderr, "Usage\n");
            return -1;
        }

        if (strcmp("unpack", argv[1]) == 0) {
            if (argc == 4) {
                return unpack(argv[2], argv[3]);
            } else {
                fprintf(stderr, "Usage\n");
                return -1;
            }
        } else if (strcmp("merge", argv[1]) == 0) {
            fprintf(stderr, "Not implemented yet\n");
            return -1;
        } else {
            fprintf(stderr, "Usage\n");
            return -1;
        }

        return 0;
}
