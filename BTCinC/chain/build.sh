#!/bin/sh
set -e
cc -Wall -Wextra -O2 -I. -I../sha256 ../sha256/sha256.c chain.c btc.c -o btc
cc -Wall -Wextra -O2 -I. -I../sha256 ../sha256/sha256.c chain.c attack.c -o attack
echo "built ./btc and ./attack"
