#!/bin/sh
# Run the full attack on N independent freshly mined chains.
# usage: ./experiment.sh [N]     (default 20)
set -e
N=${1:-20}
cd "$(dirname "$0")"
./build.sh > /dev/null
mkdir -p trials
cd trials
echo "trial,hashes_tried,seconds" > results.csv
i=1
while [ "$i" -le "$N" ]; do
    rm -f chain.txt chain_original.txt chain_forged.txt
    ../btc init > /dev/null
    ../btc add "alice->bob: 5" > /dev/null
    ../btc add "bob->carol: 2" > /dev/null
    ../btc add "carol->dave: 1" > /dev/null
    ../btc add "dave->alice: 3" > /dev/null
    cp chain.txt chain_original.txt
    row=$(../attack 2 "bob->mallory: 2" | awk '/hashes tried/{h=$4} /wall-clock/{s=$4} END{print h "," s}')
    echo "$i,$row" >> results.csv
    echo "trial $i: $row"
    i=$((i + 1))
    sleep 1     # timestamps are in whole seconds; a new second gives a new set of hashes
done
echo
awk -F, 'NR>1 { n++; s+=$2; ss+=$2*$2; if (min==""||$2<min) min=$2; if ($2>max) max=$2 }
         END { m=s/n; sd=sqrt((ss-n*m*m)/(n-1));
               printf "n=%d  mean=%.0f  sd=%.0f  min=%d  max=%d  (expected 262144 for 4 blocks)\n", n, m, sd, min, max }' results.csv
