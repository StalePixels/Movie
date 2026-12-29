# Movie Enhancer

The detective game that Dusko Dimitrijevic wrote for Imagine in 1986, for the ZX Spectrum, as a program of its own for the ZX Spectrum Next. It is the same game: the same 255 rooms, people, words, rules and speed. The pictures have 256 colours, and people walk smoothly at 50 or 60 pictures a second. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/office.png" width="256" height="192" alt="Marlow in his office. He asks: where is the tape"> <img src="docs/screenshots/bomb.png" width="256" height="192" alt="A bomb goes off beside a man in a blue suit"> <img src="docs/screenshots/piano.png" width="256" height="192" alt="A man speaks to Marlow in a room with a piano and rows of chairs">

New York in the thirties. Jack Marlow looks for a tape in a house full of gangsters. Two girls who look alike walk through it.

## Get the game

The game is on SPUN, the Next's package manager: [Movie Enhancer](https://spun.nextbestnetwork.com/catalogue/cvo8j7). On a Next with SPUN:

```
.spun get cvo8j7
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/cvo8j7/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/movie](https://www.stalepixels.com/dev/spooge/movie/).

## What you need

- A ZX Spectrum Next, with 1 MB or 2 MB.
- `Movie.nex`.
- The original tape file, `Movie.tzx`, 50625 bytes. The program reads its pictures, rooms and words from it. Put it in the folder of `Movie.nex`. When it is not there and the Next is on a WiFi network, the program downloads it at the first start.

You must own the original or be allowed to use it. It belongs to its owners.

## Controls

At the start the keys move Marlow:

| What | Keys |
|---|---|
| turn left | SHIFT, X, V, N, SYMBOL SHIFT |
| turn right | Z, C, SPACE, M, B |
| walk | Q to P |
| the arrow, or Marlow | any digit |

A digit lets go of Marlow. Then left and right move the arrow to an icon, and a digit does what the icon says. A to ENTER goes back to Marlow at once.

| Icon | What it does |
|---|---|
| arrows | the next pocket |
| hand, down | drops what is in the pocket |
| hand, up | takes what lies in front of Marlow |
| gun | shoots |
| foot | moves Marlow again |
| balloon | Marlow speaks: type, and end with ENTER |
| fist | punches |
| zigzag | throws what is in the pocket |
| H | holds the game. The same again goes on |
| A | ends the game. The same again is yes, another icon is no |

On the title, O shows the options, and any other key starts. In the options, C changes the answer and any other key goes on: keyboard, Kempston, Sinclair or cursor joystick, then ROTAT, where left and right turn Marlow, or DIRECT, where the stick shows where he goes, then IQ, with which he finds his way round corners.

## Build

You need Docker, git, GNU make and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

```
make            build/debug/Movie.nex
make release    build/release/Movie.nex
```

The build does not need the original. The tools for the pictures, the map and the tests read it in `original/`, which git ignores.

## More

- [AGENTS.md](AGENTS.md): how the program works.
- [docs/map.md](docs/map.md): the original, its data and its rules.
- [gfx/README.md](gfx/README.md): pictures and masks. `tools/art/make.py` paints them all.
- [test/README.md](test/README.md): the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
