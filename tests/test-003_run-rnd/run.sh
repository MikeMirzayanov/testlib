#!/bin/bash
set -eo pipefail

bash ../scripts/compile src/gen.cpp
bash ../scripts/test-ref r1 $VALGRIND ./gen 10 100
bash ../scripts/test-ref r2 $VALGRIND ./gen 100 1000
rm -f gen gen.exe

bash ../scripts/compile src/rnd-v2.cpp
for mode in default 0 1; do
    $VALGRIND ./rnd-v2 "$mode"
done
$VALGRIND ./rnd-v2
$VALGRIND ./rnd-v2 10 100
for mode in zero negative range weight perm distinct partition; do
    status=0
    ./rnd-v2 "$mode" 2>rnd-v2.err || status=$?
    if [[ $status != 3 ]] || ! grep -q '^FAIL random_t:' rnd-v2.err; then
        echo "Unexpected result for rnd-v2 $mode (exit $status)"
        cat rnd-v2.err
        exit 1
    fi
done
echo "Random generator versions 0, 1 and 2 passed"
rm -f rnd-v2 rnd-v2.exe rnd-v2.err
