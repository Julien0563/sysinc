#ifndef SHA256_H
#define SHA256_H

#include <stddef.h>
#include <stdint.h>

/* Hash len bytes at data; writes 32 raw bytes to out. */
void sha256(const void *data, size_t len, uint8_t out[32]);

/* Same, but writes 64 lowercase hex chars plus a NUL to out. */
void sha256_hex(const void *data, size_t len, char out[65]);

#endif
