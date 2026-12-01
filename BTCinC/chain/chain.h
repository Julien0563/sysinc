#ifndef CHAIN_H
#define CHAIN_H

#include <stddef.h>
#include <stdint.h>

#define TX_LEN 64

typedef struct {
    uint32_t index;
    uint64_t timestamp;
    char prev_hash[65];   /* hex of previous block's hash */
    char tx[TX_LEN];      /* plain-text transaction, e.g. "alice->bob: 5" */
    uint64_t nonce;
    char hash[65];        /* hex of this block's hash */
} block_t;

typedef struct {
    block_t *blocks;
    size_t len, cap;
} chain_t;

/* Hash of the block's fields (not including its own hash field). */
void block_hash(const block_t *b, char out[65]);

/* Does the hex hash start with `difficulty` zero hex digits? */
int hash_meets(const char hex[65], int difficulty);

/* Search for a nonce that meets difficulty. Returns hashes tried. */
uint64_t block_mine(block_t *b, int difficulty);

void chain_init(chain_t *c);
void chain_free(chain_t *c);

/* Mine and append a block. First block gets an all-zero prev_hash.
   Returns hashes tried (0 on allocation failure). */
uint64_t chain_add(chain_t *c, const char *tx, int difficulty);

/* Returns -1 if the chain is valid, otherwise the index of the first bad block. */
long chain_verify(const chain_t *c, int difficulty);

int chain_save(const chain_t *c, const char *path);   /* 0 on success */
int chain_load(chain_t *c, const char *path);         /* 0 on success */

#endif
