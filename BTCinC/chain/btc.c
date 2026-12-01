#include "chain.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int difficulty(void)
{
    const char *e = getenv("BTC_DIFFICULTY");
    return e ? atoi(e) : 4;
}

static const char *path(void)
{
    const char *e = getenv("BTC_CHAIN");
    return e ? e : "chain.txt";
}

static void usage(const char *prog)
{
    fprintf(stderr,
            "usage: %s init              create chain.txt with a genesis block\n"
            "       %s add \"tx text\"    mine and append a block\n"
            "       %s verify            check every hash and link\n"
            "       %s print             show the chain\n"
            "env: BTC_DIFFICULTY (hex zeros, default 4), BTC_CHAIN (default chain.txt)\n",
            prog, prog, prog, prog);
}

int main(int argc, char *argv[])
{
    chain_t c;
    uint64_t tries;
    long bad;
    size_t i;

    if (argc < 2) { usage(argv[0]); return 2; }

    if (strcmp(argv[1], "init") == 0) {
        chain_init(&c);
        tries = chain_add(&c, "genesis", difficulty());
        if (chain_save(&c, path()) != 0) { perror(path()); return 1; }
        printf("created %s (genesis mined in %llu hashes)\n", path(), (unsigned long long)tries);
        chain_free(&c);
        return 0;
    }

    if (chain_load(&c, path()) != 0) {
        fprintf(stderr, "cannot load %s (run init first?)\n", path());
        return 1;
    }

    if (strcmp(argv[1], "add") == 0 && argc == 3) {
        tries = chain_add(&c, argv[2], difficulty());
        if (chain_save(&c, path()) != 0) { perror(path()); return 1; }
        printf("block %zu mined in %llu hashes\n", c.len - 1, (unsigned long long)tries);
    } else if (strcmp(argv[1], "verify") == 0) {
        bad = chain_verify(&c, difficulty());
        if (bad < 0) {
            printf("chain valid (%zu blocks)\n", c.len);
        } else {
            printf("INVALID: first bad block is #%ld\n", bad);
            chain_free(&c);
            return 1;
        }
    } else if (strcmp(argv[1], "print") == 0) {
        for (i = 0; i < c.len; i++)
            printf("#%u  nonce=%-8llu hash=%.16s...  tx=%s\n", c.blocks[i].index,
                   (unsigned long long)c.blocks[i].nonce, c.blocks[i].hash, c.blocks[i].tx);
    } else {
        usage(argv[0]);
        chain_free(&c);
        return 2;
    }
    chain_free(&c);
    return 0;
}
