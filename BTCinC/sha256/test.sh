#!/bin/sh
# Compare our sha256 against the system tool on edge-case sizes.
set -e
cc -Wall -Wextra -O2 sha256.c shacli.c -o shacli
if command -v sha256sum >/dev/null 2>&1; then REF="sha256sum"; else REF="shasum -a 256"; fi
fail=0
for n in 0 1 3 55 56 57 63 64 65 119 120 128 1000 1000000; do
    if [ "$n" -eq 0 ]; then : > t.bin; else head -c "$n" /dev/urandom > t.bin; fi
    a=$(./shacli t.bin | cut -d' ' -f1)
    b=$($REF t.bin | cut -d' ' -f1)
    if [ "$a" = "$b" ]; then echo "ok   $n bytes"; else echo "FAIL $n bytes"; fail=1; fi
done
rm -f t.bin
[ $fail -eq 0 ] && echo "ALL PASS"
exit $fail
