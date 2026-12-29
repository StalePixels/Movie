# Movie

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/Movie.nex`. `make release` builds `build/release/Movie.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How this game works

`docs/map.md` has the original's data and rules. Read it before you change `src/rules/`.

| Path | What it is |
|---|---|
| `src/main.c` | the start, the title with its options, and the order of rooms and passes |
| `src/game/` | main memory: the state, the interrupt, sound, keys, and the queue of pictures |
| `src/rules/` | bank `rules`, 16: the rules. They change the state and never draw |
| `src/words/` | bank `words`, 18: what the player's words mean, and what people want. The rules call it through `understand()` and `minds()` in `src/main.c` |
| `src/view/` | bank `view`, 17: rooms, sprites, panel and balloon. They read the state |
| `src/rooms/` | page `rooms`, 44: the colours of the rooms, which `tools/art/palette.py` writes |
| `tools/map/` | the map of the original. `pictures.py` writes `gfx/pictures.json` and `src/view/strips.h` |
| `tools/art/` | the programs that paint the pictures. `make.py` runs all of them and makes the masks |

`src/game/pages.h` has the plan of the RAM. After the start nothing loads from the card, and the low half of the memory is the game's: a page of pictures at 0x0000, a page of the hidden screen at 0x2000, and the original's bytes at 0x4000 to 0x7FFF, at their own addresses. `ORIG()` reads them. `far_byte()` reads the original above that, and changes MMU1.

**Pictures.** The original makes people from parts that they share. Each part is a strip with a mask of its own. `build.c` puts the pictures together at the start, by the original's table.

**Time.** The interrupt counts time in 1/300 s, so 60 Hz has the same speed. A pass of the rules is 26 of them. `pass_show` makes a picture for each frame of a pass, with every mover between its old place and its new one.

**Pictures ahead.** `movers_frame` puts the sprites of a picture in a queue, and the interrupt shows one in each frame (`src/game/show.c`). Two can wait, so the rules can take more than what is left of one frame. A change of the room itself is painted in the hidden screen, and its patch goes with the first picture of the pass.

**Movers.** A thing is painted with the room until it changes. Then it becomes hardware sprites, and the room is painted without it. After 100 passes without a change it is painted again. People are always movers. The nearest mover has the lowest sprite. Painted things in front of a mover are cut out of its patterns, and movers with nothing in front and the same picture share their patterns.

**Colours.** Layer 2 and the sprites have the same palette: 0 to 159 for all rooms, 160 to 223 for walls, floor and doors, 224 the title page, 232 to 235 the balloon. The balloon's colours have the priority bit of Layer 2, so it is in front of the sprites. Index 227 is transparent.

### Rules for a change

- A variable in a bank has no starting value in the NEX. Set it in `rules_start`, `game_begin` or `view_start`. Constants are right.
- `src/rules/` and `src/view/paint.c` also compile on a computer with `-DHOST`, for the tests. Keep the Next out of them.
- The order in which the rules ask for `chance()` and `dice()` is part of the game.
- Faults of the original that a player can see stay, with a comment.
- `far` and `near` are words of the compiler. Do not use them as names.
- Nothing that the interrupt uses can be in a bank. It puts back the MMU slots that it changes.
- The interrupt writes to port 0x303B. A pattern goes to the sprites with interrupts off.
- `make` does not compare the pages of the banks with those in `gfx/pictures.json`. Compare them with `src/game/pages.h`.
- Run the test that covers the change: `test/README.md`.
