#include "chain.h"
#include "sha256.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

void block_hash(const block_t *b, char out[65])
{
    char buf[256];
    int n = snprintf(buf, sizeof buf, "%u|%llu|%s|%s|%llu",
                     b->index, (unsigned long long)b->timestamp,
                     b->prev_hash, b->tx, (unsigned long long)b->nonce);
    sha256_hex(buf, (size_t)n, out);
}

int hash_meets(const char hex[65], int difficulty)
{
    int i;
    for (i = 0; i < difficulty; i++)
        if (hex[i] != '0')
            return 0;
    return 1;
}

uint64_t block_mine(block_t *b, int difficulty)
{
    uint64_t tries = 0;
    b->nonce = 0;
    for (;;) {
        block_hash(b, b->hash);
        tries++;
        if (hash_meets(b->hash, difficulty))
            return tries;
        b->nonce++;
    }
}

void chain_init(chain_t *c)
{
    c->blocks = NULL;
    c->len = 0;
    c->cap = 0;
}

void chain_free(chain_t *c)
{
    free(c->blocks);
    chain_init(c);
}

static int grow(chain_t *c)
{
    if (c->len == c->cap) {
        size_t ncap = c->cap ? c->cap * 2 : 8;
        block_t *nb = realloc(c->blocks, ncap * sizeof *nb);
        if (!nb)
            return -1;
        c->blocks = nb;
        c->cap = ncap;
    }
    return 0;
}

uint64_t chain_add(chain_t *c, const char *tx, int difficulty)
{
    block_t *b;
    char *p;

    if (grow(c) != 0)
        return 0;
    b = &c->blocks[c->len];
    memset(b, 0, sizeof *b);
    b->index = (uint32_t)c->len;
    b->timestamp = (uint64_t)time(NULL);
    if (c->len == 0)
        memset(b->prev_hash, '0', 64);
    else
        memcpy(b->prev_hash, c->blocks[c->len - 1].hash, 65);
    strncpy(b->tx, tx, TX_LEN - 1);
    for (p = b->tx; *p; p++)            /* keep the file format unambiguous */
        if (*p == '|' || *p == '\n' || *p == '\r')
            *p = '_';
    c->len++;
    return block_mine(&c->blocks[c->len - 1], difficulty);
}

long chain_verify(const chain_t *c, int difficulty)
{
    size_t i;
    char h[65];

    for (i = 0; i < c->len; i++) {
        const block_t *b = &c->blocks[i];
        if (b->index != i)
            return (long)i;
        block_hash(b, h);
        if (strcmp(h, b->hash) != 0 || !hash_meets(b->hash, difficulty))
            return (long)i;
        if (i > 0 && strcmp(b->prev_hash, c->blocks[i - 1].hash) != 0)
            return (long)i;
    }
    return -1;
}

int chain_save(const chain_t *c, const char *path)
{
    FILE *fp = fopen(path, "w");
    size_t i;
    if (!fp)
        return -1;
    for (i = 0; i < c->len; i++) {
        const block_t *b = &c->blocks[i];
        fprintf(fp, "%u|%llu|%s|%s|%llu|%s\n", b->index,
                (unsigned long long)b->timestamp, b->prev_hash, b->tx,
                (unsigned long long)b->nonce, b->hash);
    }
    return fclose(fp) == 0 ? 0 : -1;
}

int chain_load(chain_t *c, const char *path)
{
    FILE *fp = fopen(path, "r");
    char line[512];

    chain_init(c);
    if (!fp)
        return -1;
    while (fgets(line, sizeof line, fp)) {
        block_t b;
        unsigned idx;
        unsigned long long ts, nonce;
        char prev[65], tx[TX_LEN], hash[65];

        if (sscanf(line, "%u|%llu|%64[0-9a-f]|%63[^|]|%llu|%64[0-9a-f]",
                   &idx, &ts, prev, tx, &nonce, hash) != 6) {
            fclose(fp);
            chain_free(c);
            return -1;
        }
        memset(&b, 0, sizeof b);
        b.index = idx;
        b.timestamp = ts;
        strcpy(b.prev_hash, prev);
        strcpy(b.tx, tx);
        b.nonce = nonce;
        strcpy(b.hash, hash);
        if (grow(c) != 0) {
            fclose(fp);
            chain_free(c);
            return -1;
        }
        c->blocks[c->len++] = b;
    }
    fclose(fp);
    return 0;
}
