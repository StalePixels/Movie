#!/bin/sh
# Builds compare and runs it: run.sh [SEEDS] [PASSES]. ROM48 is a 48K Spectrum ROM.
cd "$(dirname "$0")/../.." || exit 1
: "${ROM48:?set ROM48 to the file of a 48K Spectrum ROM}"
mkdir -p build/test build/map
python3 -B tools/map/orig.py build/map/mem.bin || exit 1
cc -O2 -w -DHOST -std=gnu99 -Isrc -o build/test/compare test/rules/compare.c src/rules/*.c src/words/*.c src/game/state.c src/game/common.c || exit 1
seq 0 "${1:-8}" | xargs -P 8 -I N sh -c 'build/test/compare build/map/mem.bin "$ROM48" N '"${2:-20000}"' > build/test/compare-N.txt 2>&1'
cat build/test/compare-*.txt | tail -"${3:-30}"
