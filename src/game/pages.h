/* The RAM of the game, in 8K pages. src/spooge.h has the pages of the start-up,
 * gfx/pictures.json those of the original and of the strips.
 *
 * 18 to 23    Layer 2, what the player sees
 * 32, 33      code bank rules (banks.mk)
 * 34, 35      code bank view (banks.mk)
 * 36, 37      code bank words (banks.mk)
 * 43          the sprites of the pictures that wait, and the cell of movers.c
 * 44          the palettes of the rooms
 * 45 to 47    more pictures of things
 * 48 to 53    the original from 0x4000, as it is when it runs
 * 54 to 67    the strips that pictures are made of, and the panel
 * 68 to 83    the pictures of things, put together
 * 84 to 89    the picture that is being drawn, in the form of Layer 2
 * 90 to 95    walls and floor of the room, with nothing in it
 *
 * After the start, the CPU sees:
 * 0x0000      a page of pictures, 0x2000 a page of the drawing
 * 0x4000      pages 48 and 49, so ORIG() works in every bank
 * 0x8000      main memory, 0xC000 a code bank */
#ifndef PAGES_H
#define PAGES_H

#define BANK_RULES      16
#define BANK_VIEW       17
#define BANK_WORDS      18
#define PAGE_FRONT      18
#define PAGE_QUEUE      43
#define PAGE_PALETTES   44
#define PAGE_MORE       45
#define PAGE_ORIG       48
#define PAGE_THINGS     68
#define PAGE_BACK       84
#define PAGE_ROOM       90

#endif
