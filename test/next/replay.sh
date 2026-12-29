#!/bin/sh
# replay.sh SEED SECONDS [debug|release]: the Next plays with random keys, then this
# computer replays the same game and compares the state at every call of the rules.
: "${PINESY_HARNESS:?the folder of pinesy-harness}" "${PINESY_HARNESS_IMAGES:?a folder for copies of the SD card}"
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd)
build=$root/build/${3:-release}; out=$root/build/test/replay; mkdir -p "$out"
cd "$root" || exit 1
python3 -B tools/map/orig.py "$out/mem.bin" || exit 1
cc -O1 -w -DHOST -std=gnu99 -Isrc -o "$out/replay" test/next/replay.c src/rules/*.c src/words/*.c src/game/state.c src/game/common.c || exit 1
n=seed$1
{
echo "put $build/Movie.nex /movie/Movie.nex"
echo "put $root/original/Movie.tzx /movie/Movie.tzx"
echo 'autostart .cd "/movie"'
echo 'autostart .nexload Movie.nex'
printf 'no-network\nmame -nothrottle\nseconds %s\ntimeout 100\n' "$2"
} > "$out/$n.scn"
MOVIE_VARS=$("$out/replay") MOVIE_SEED=$1 MOVIE_MAP=$build/tmp/Movie.map MOVIE_LOG=$out/$n.log PINESY_HARNESS_PROBE=$here/replay.lua \
PINESY_HARNESS_RUNS=$out PINESY_HARNESS_IMAGES=$PINESY_HARNESS_IMAGES \
timeout -k 5 110 python3 "$PINESY_HARNESS/run.py" "$out/$n.scn" > "$out/$n.out" 2>&1
grep LUA "$out/$n/latest/mame.log"
image=$(readlink "$out/$n/latest/sd.img") && [ -f "$image" ] && rm "$image"
grep MISSING "$out/$n.log"
printf 'seed %s: ' "$1"; "$out/replay" "$out/mem.bin" "$out/$n.log"
