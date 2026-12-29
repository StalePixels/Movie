# The map of the original

`Movie.tzx`, 50625 bytes, CRC32 0x38567363, is the tape of 1986. Places are offsets in this file. Addresses are those of the running game. All numbers with `0x` are hexadecimal.

`tools/map/orig.py` gives the memory of the running game, with the place in the file of each byte. The other programs in `tools/map/` read through it: `graphics.py` the pictures, `rooms.py` the rooms, `used.py` the pictures that the game can show. `dis.py` lists the code, `pictures.py` writes `gfx/pictures.json`, and `check.py` decodes everything.

## From the tape to memory

The tape has a Speedlock loader, and the long block has plain data: `1983:48640`.

| Place | In memory |
|---|---|
| `1983:6912` | the loading screen |
| `8895:41728` | loaded to 0x5D00, up to the end of memory |

The first code, at 0xB9AD, moves two parts and goes to 0xE000: 0x2721 bytes from 0x5DE0 to 0x5B00, and 0x1100 bytes from 0x8500 to 0x8400. So the running game has these pieces:

| Place | Address | Length |
|---|---|---|
| 9119 | 0x5B00 | 0x2721 |
| 19135 | 0x8400 | 0x1100 |
| 23231 | 0x9500 | 0x6B00 |

## Things

Everything in a room is a thing, a record of 16 bytes, or 32 when it can act. The list starts at 0x8100: the balloon, its tail, what flies (0x8140), three items (0x8160), the two girls (0x81C0), the hero (0x8200), then what the room has (0x8220). A 0 ends it.

| Byte | What it is |
|---|---|
| 0 | bit 0: draw it again. 1: mirrored. 3: 32 bytes long. 4: it falls and can be pushed. 5 and 6: the way it looks, 5 set for a growing coordinate, 6 set for x. 7: always set |
| 1 | the number of its picture. 0: nobody sees it |
| 2 to 7 | x and half its size, y and half its size, the height of its foot and its own height |
| 8 to 19 | its place on the screen, for the drawing |
| 20 | people: bits 5 to 7 are moods (close, on the way, blocked), the others count the blows |
| 21, 22 | the place in an animation, or the fraction of the height and the speed |
| 23 | what it does |
| 24 to 26 | what it wants to do next. A pass takes the first one that is not 0 |
| 27 | passes until it thinks again |
| 28 | people: added to the picture numbers. Things that fly: how the speed changes |
| 29 | the character, or the number of the item |
| 30 | bit 0: the foot. 1: it can leave the room. 2: it has turned. 3: it is at a wall. 4 to 7: the side where it leaves |
| 31 | pixels in a pass |

The screen has x = (x - half) + (y - half) + left - 0x80 and, from the bottom up, y = ((y - half) - (x + half)) / 2 + height + up. A list at 0x695F, and one at 0x6997 for mirrored things, move some pictures by 1 or 2 pixels.

## Rooms

There are 255 rooms, 1 to 0xFF. The next room is 1 or 16 away. A list at 0xA01C has the exceptions: from, to, and the room that is there instead. The game starts in room 0x96.

The list of rooms starts at 0x5B00. Each record starts with its own length.

- Byte 1: the colour in bits 5 to 7, and the number of the set of doors in bits 0 to 4. Bit 4 of the next byte adds 32 to it.
- Byte 2: how many things can move, in bits 0 to 3. Bits 5 to 7, plus 1, are the number of bytes that come next, with two bits for each thing: its side and its way.
- Then the places of the things that can move. An odd byte is twice the height plus 1, with x and y after it. An even byte is twice the number of a place in the table at 0xB846, on the floor.
- Then the things: the number of the picture, and a place in the same form. A thing that can move has 3 empty bytes, and the game keeps its place there. 0xFF takes in another list: its address and its length.

The sets of doors start at 0x7F00, also with their lengths. The first byte says which walls show, the second has the corner's number in bits 0 to 3, the wall paper in bits 4 to 6, and the kind of edge line in bit 7. The other bytes are doors: bits 0 and 1 the side, 2 and 3 the place on it. The corners are at 0x7FC0: left, up, and the far limits of x and y.

A door is three things: the lintel and two posts. The walls are drawn in columns of 16 pixels, with a gap for each door.

The sizes of all things are at 0x7D00, 2 bytes each: half x in 5 bits, half y in 5, the height in 6.

## Pictures

The table at 0xD000 has the address of each picture. A picture starts with a byte that has its width in bytes less 1 in bits 0 to 2 and its form in bits 6 and 7, then its height.

| Form | What comes next |
|---|---|
| 3 | the picture. It has no mask |
| 2 | the picture, then the mask |
| 1 | the address of the mask, then the picture |
| 0 | parts, one under the other. Bits 4 and 5, plus 1, plus bit 3, are their number. Each has a height, the address of the picture and that of the mask |

A mask has its bits in the other order, from right to left. A set bit in it lets the background show.

People have picture numbers below 0xA4. A man in a coat starts at 0, a man in a suit at 0x1F, and a woman at 0x42. The animations are at 0xE003: rows of picture numbers, and bit 7 starts a row. The turns are at 0xCED6.

The panel is a bitmap of 256x24 at 0x8460, the balloon is 64x28 at 0xD202, its tail 16x12 at 0xCF44. The letters are at 0x9DEE, 6 bytes each, and a clear bit is ink. Characters count from A = 4. 3 is a space, 0x1E to 0x21 are `.`, `,`, `?` and `!`, 0x22 is an apostrophe, and digits start at 0x23.

Which of two things is drawn first: `is_behind` in `src/view/paint.c` has the rule. A sort puts all of them in order.

## A pass

The game runs in passes of about 300000 T-states, 4 1/3 frames. The original waits less when it has drawn more. The order: the panel, the drawing, the panel, all acts, the panel, the story, the minds, the panel, the balloon, the panel, the girls who leave, the hero who leaves.

**Moves.** A step goes along x or y. Two things meet when they overlap or touch in x and y, and overlap in height. A thing that stands is a wall. When only a corner is in the way, a person turns to the free side, or slips round by 1 pixel. The option IQ switches this off. What can be pushed goes first, and the one who pushes waits. When two contacts disagree, the original goes on with a wrong pointer, into the ROM. `in_rom` in `src/rules/move.c` has the bytes that it finds there.

**Acts**, by byte 23: 1 walk, 2 and 3 turn, 4 the player types, 5 and 6 speak, 7 the next pocket, 8 drop, 9 take, 0x0A throw, 0x0B punch, 0x0C shoot, 0x0D and 0x0E fly and fall, 0x0F blink, 0x10 a step back, 0x11 die, 0x12 a bullet, 0x13 go to and fro, 0x14 explode, 0x15 the game stands still, 0x16 the question before the end.

- A turn needs its place in a row of 8: 2 of 8 turns do nothing.
- A bullet goes 8 pixels in a pass, and kills. A man dies at the eighth blow, and the hero at the thirty-second. A thrown bomb explodes when it has bounced three times, and kills everyone near it. An armour, a ball or a dog that someone touches kills him.
- Who dies falls to dust in 42 passes. Each death counts as a point.

**Pockets.** The hero has 4. He takes what lies within 4 pixels of a place 8 pixels before him and below height 0x40, and one gun at most. The 23 items are at 0x6A00, 11 bytes each: picture, room, x, y, height, shots, then the last five as a new game has them.

**People** have a character in byte 29. Its bits 0 to 2: 1 a fighter, 2 one who comes near and talks, all others come to the hero and talk. Bits 3 to 5: how he fights. Bit 6: he shoots. Bit 7: he punches. `src/words/mind.c` has the choices. The two girls go from room to room by tables at 0x9352 and 0x9392, two bits for each room, and look alike.

**Talk.** The balloon has 3 lines of 9 characters. The words of the game are at 0x7A0D, bit 7 on the first letter of each. Its phrases are at 0x76B8: words, and codes with bit 7 for spaces and signs. What the player types is compared with lists: rooms with a secret word at 0x77E4, single words at 0x7630, pairs at 0x7651, questions at 0x763C, rows of keys at 0x7808. Each list has the kind of answer, and people in the room say it when they think again. Room 0x79 has a word from the ROM that makes the hero fast and immortal.

**Story.** The list at 0x72F8 has a room and what happens there: the low half is the phrase, 0x32 and up, the high half what ends it. 1 nobody is left in the room, 2 the hero has the gun, 3 to 5 he brings a telephone, a bag or a bottle, 6 he brings the tape. The girl says the phrase until then. Each one gives 8 points. With the tape in room 0x96 the game is won: the radio plays it for 256 passes.

**Points.** The score and the number of rooms are shown as n * 100 / 256.

**Random numbers.** `s = (s + 1) * 21`, one byte, and the number is its high half. Other choices take a bit of the refresh register.

## Keys

The original has the lower row for left and right, half a row each, the A row for down, the Q row for up and the digits for the button. Kempston, the Sinclair stick on 6 to 0, and the cursor keys are choices of the title. Up moves the hero or the arrow, left and right turn him or choose an icon. The option DIRECT makes the stick point to where he goes.

## Sounds

All sounds are short tones of the beeper. A tone has 1000 steps of 56 T-states, and an edge after each 5 (icon), 8 (letter), 0x28 (something hits a wall) or 0x78 steps (it hits the floor). A foot step is 48 edges with random times from the ROM.

## Faults of the original

These stay: the wrong pointer in a move, and the length of the last word in place of the number of words.

These are gone: the original crashes for some sentences with BYE, because the list has a wrong address. It draws wide pictures past the end of its buffer, over the last answer. Dead while he types, the hero could not move in the next game.

## What is in no item

`python3 tools/map/check.py` lists these parts of the file. They are:

- instructions that other instructions change, which the listing cannot follow: 0xEBB7 to 0xEC00, 0xED3A, 0xEED8, 0xF23D to 0xF27B, 0xF42E, 0xF509
- work space, with what was there when the tape was made: 0x8221 to 0x83FF, 0x94DF, 0x95FE, 0x9634, 0x9CDB to 0x9CF1, 0xB9AC, 0xB9C7, 0xD5C1, 0xFFF2
- parts of pictures that no number, or only a number that nobody can have, leads to: 0x87EE to 0x89D0, 0x9845, 0x9EFC, 0xADF0 to 0xAEAE, 0xB0D0, 0xB309 to 0xB5B5, 0xBE89, 0xC645, 0xCF5C, 0xD8BA to 0xDA1A, 0xDFF9
- unknown, and no code or table leads there: 0x69E7, 0x6AFD, 0x7951, 0x9CF9 to 0x9DED, 0x9F76 to 0xA01A, 0xB5D4 to 0xB6AB, 0xD2E2 to 0xD3C1

