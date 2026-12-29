#!/bin/sh
# look.sh NAME SECONDS "KEYS" "SNAP TIMES" [debug|release]: runs the game on the
# Next in Pinesy, from the SD card, with no window and no sound. It prints the
# folder with the log and the pictures.
#   KEYS   steps of look.lua, with a space between them
#   MOVIE_NET=1  the original is not on the card, so the game downloads it
#   MOVIE_HZ=60  60 frames in a second
#   MOVIE_PROBE=sound  the changes of the AY registers too, in NAME.log.ay
: "${PINESY_HARNESS:?the folder of pinesy-harness}" "${PINESY_HARNESS_IMAGES:?a folder for copies of the SD card}"
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd)
build=$root/build/${5:-release}; out=$root/build/test/look; mkdir -p "$out"
{
echo "put $build/Movie.nex /movie/Movie.nex"
[ "$MOVIE_NET" ] || echo "put $root/original/Movie.tzx /movie/Movie.tzx"
[ "$MOVIE_HZ" = 60 ] && echo 'autostart OUT 9275,5: OUT 9531,5'
echo 'autostart .cd "/movie"'
echo 'autostart .nexload Movie.nex'
[ "$MOVIE_NET" ] || printf 'no-network\nmame -nothrottle\n'
printf "seconds %s\ntimeout 100\nsnap %s\n" "$2" "$4"
[ "$MOVIE_SCN" ] && printf "%b\n" "$MOVIE_SCN"
} > "$out/$1.scn"
MOVIE_MAP=$build/tmp/Movie.map MOVIE_KEYS=$3 MOVIE_LOG=$out/$1.log PINESY_HARNESS_PROBE=$here/${MOVIE_PROBE:-look}.lua \
PINESY_HARNESS_RUNS=$out PINESY_HARNESS_IMAGES=$PINESY_HARNESS_IMAGES \
timeout -k 5 110 python3 "$PINESY_HARNESS/run.py" "$out/$1.scn" > "$out/$1.out" 2>&1
image=$(readlink "$out/$1/latest/sd.img") && [ -f "$image" ] && rm "$image"
echo "$out/$1/latest"
