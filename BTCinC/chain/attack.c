/* attack.c -- rewrite history on our own toy chain by re-mining it.
 *
 * usage: attack <target_index> "<new tx>" [extra_blocks]
 *
 * Reads chain_original.txt, replaces the transaction in block <target_index>,
 * re-mines that block and every block after it (each prev_hash changed), then
 * mines extra blocks until the forged chain is LONGER than the original.
 * Writes chain_forged.txt and prints a cost report.
 */
#include "chain.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

/* Measure raw hashing speed of this machine running our own sha256. */
static double measure_rate(void)
{
    block_t b;
    char h[65];
    uint64_t i, n = 1000000;
    double t0, t1;

    memset(&b, 0, sizeof b);
    memset(b.prev_hash, '0', 64);
    strcpy(b.tx, "benchmark");
    t0 = now();
    for (i = 0; i < n; i++) {
        b.nonce = i;
        block_hash(&b, h);
    }
    t1 = now();
    return (double)n / (t1 - t0);
}

int main(int argc, char *argv[])
{
    const char *in = "chain_original.txt", *out = "chain_forged.txt";
    const char *env;
    int difficulty = 4, extra = 1;
    double real_hashes = 4.3e23;          /* rough hashes per real Bitcoin block; see note in the post */
    chain_t c;
    size_t orig_len, target, i, redone;
    uint64_t tries = 0, expected;
    double t0, t1, secs, rate, real_secs, d;
    char old_tx[TX_LEN], *p;
    long bad;

    if (argc < 3 || argc > 4) {
        fprintf(stderr, "usage: %s <target_index> \"<new tx>\" [extra_blocks]\n", argv[0]);
        return 2;
    }
    if ((env = getenv("BTC_DIFFICULTY")) != NULL) difficulty = atoi(env);
    if ((env = getenv("BTC_REAL_HASHES_PER_BLOCK")) != NULL) real_hashes = atof(env);
    target = (size_t)strtoul(argv[1], NULL, 10);
    if (argc == 4) extra = atoi(argv[3]);
    if (extra < 1) extra = 1;           /* must end up strictly longer */

    if (chain_load(&c, in) != 0) { fprintf(stderr, "cannot load %s\n", in); return 1; }
    if (chain_verify(&c, difficulty) >= 0) {
        fprintf(stderr, "%s is not a valid chain at difficulty %d; nothing to attack\n", in, difficulty);
        return 1;
    }
    if (target >= c.len) {
        fprintf(stderr, "target %zu out of range (chain has %zu blocks)\n", target, c.len);
        return 1;
    }
    orig_len = c.len;

    strcpy(old_tx, c.blocks[target].tx);
    memset(c.blocks[target].tx, 0, TX_LEN);
    strncpy(c.blocks[target].tx, argv[2], TX_LEN - 1);
    for (p = c.blocks[target].tx; *p; p++)
        if (*p == '|' || *p == '\n' || *p == '\r') *p = '_';

    printf("target block #%zu: \"%s\"  ->  \"%s\"\n", target, old_tx, c.blocks[target].tx);

    t0 = now();
    for (i = target; i < orig_len; i++) {              /* redo the rewritten block and everything after it */
        if (i > 0)
            memcpy(c.blocks[i].prev_hash, c.blocks[i - 1].hash, 65);
        tries += block_mine(&c.blocks[i], difficulty);
    }
    for (i = 0; i < (size_t)extra; i++)                /* out-grow the original chain */
        tries += chain_add(&c, "attacker: extra block", difficulty);
    t1 = now();

    secs = t1 - t0;
    redone = (orig_len - target) + (size_t)extra;

    if (chain_save(&c, out) != 0) { perror(out); return 1; }
    bad = chain_verify(&c, difficulty);

    d = 1.0;
    for (i = 0; i < (size_t)difficulty; i++) d *= 16.0;
    expected = (uint64_t)(d * (double)redone);
    rate = measure_rate();
    real_secs = real_hashes * (double)redone / rate;

    printf("\n=== result ===\n");
    printf("original chain length : %zu\n", orig_len);
    printf("forged chain length   : %zu  (%s)\n", c.len, c.len > orig_len ? "longer: network would adopt it" : "NOT longer");
    printf("forged chain valid    : %s\n", bad < 0 ? "yes" : "NO");
    printf("saved to              : %s\n", out);

    printf("\n=== cost at toy difficulty (%d hex zeros) ===\n", difficulty);
    printf("blocks re-mined       : %zu (%zu rewritten + %d extra)\n", redone, orig_len - target, extra);
    printf("hashes tried          : %llu  (expected about %llu)\n", (unsigned long long)tries, (unsigned long long)expected);
    printf("wall-clock time       : %.4f s\n", secs);
    printf("this machine's rate   : %.0f hashes/s\n", rate);

    printf("\n=== extrapolation to real Bitcoin ===\n");
    printf("assumed hashes/block  : %.2e  (set BTC_REAL_HASHES_PER_BLOCK to update)\n", real_hashes);
    printf("same attack, this laptop: %.2e s = %.2e years\n", real_secs, real_secs / 3.156e7);

    chain_free(&c);
    return bad < 0 ? 0 : 1;
}
