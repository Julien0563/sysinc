#include <stdio.h>
#include <stdlib.h>
#include "sha256.h"

int main(int argc, char *argv[])
{
    FILE *fp;
    unsigned char *buf;
    long size;
    char hex[65];

    if (argc != 2) {
        fprintf(stderr, "Usage: %s <file>\n", argv[0]);
        return 1;
    }
    fp = fopen(argv[1], "rb");
    if (!fp) { perror(argv[1]); return 1; }
    fseek(fp, 0, SEEK_END);
    size = ftell(fp);
    rewind(fp);
    buf = malloc(size > 0 ? (size_t)size : 1);
    if (!buf || fread(buf, 1, (size_t)size, fp) != (size_t)size) {
        fprintf(stderr, "read error\n");
        return 1;
    }
    fclose(fp);
    sha256_hex(buf, (size_t)size, hex);
    printf("%s  %s\n", hex, argv[1]);
    free(buf);
    return 0;
}
