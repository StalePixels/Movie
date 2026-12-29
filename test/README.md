# Tests

They read the original in `original/` and write to `build/test/`.

| Test | What it checks | What it needs |
|---|---|---|
| `rules/run.sh SEEDS PASSES` | the rules against the code of the original, which runs in a small Z80 interpreter beside them: seed 0 builds every room, the others play with random keys, words and places. `TELL=1 build/test/compare build/map/mem.bin $ROM48 SEED PASSES` shows the state before a difference | `ROM48`: the file of a 48K Spectrum ROM. A C compiler |
| `paint/run.py OUT.png ROOM...` | paints rooms with the game's own code, for a person to look at | Pillow, a C compiler, the PNGs in `art/` |
| `next/replay.sh SEED SECONDS [debug]` | the compiled rules: the Next plays with random keys, then this computer plays the same game and compares the state at each call. It also names a picture that is missing | the same as `next/look.sh` |
| `next/look.sh NAME SECONDS "KEYS" "SNAPS" [debug]` | runs the game on the Next, presses keys, and reads variables | `PINESY_HARNESS`: the folder of pinesy-harness. `PINESY_HARNESS_IMAGES`: a folder for copies of the SD card |

`look.sh` with `MOVIE_PROBE=sound` also writes each change of the AY registers, and with `MOVIE_PROBE=stray` the first instruction that runs outside the program, with the stack.

`python3 tools/map/check.py` decodes the original by the map, and `tools/masks.py check` compares the masks with the PNGs.
