"""The loading screen, the panel, the balloon and the letters."""
import sys

from orig import MEM
from palette import CLEAR, RAMPS, FIRST, colour, rgb8
from paint import START, Picture


FRONT = 232     # colours in front of the sprites: paper, its shade, line, letter


def bitmap(address, wide, rows):
    return [[MEM[address + y * wide + (x >> 3)] >> (7 - (x & 7)) & 1 for x in range(8 * wide)] for y in range(rows)]


def icons():
    p = Picture(0, bitmap(0x8460, 32, 24))
    faces = ['blue', 'green', 'teal', 'steel', 'leather', 'grey', 'red', 'wood', 'suit', 'gold', 'red']
    for y in range(24):
        for x in range(256):
            left = x < 128
            k = x // 24 if left else 5 + (x - 136) // 24 if x >= 136 else 10
            v = p.p[y][x]
            inside = (x < 120 or x >= 136)
            col = (x if left else x - 136) % 24
            if not inside:
                p.out[y][x] = 0
            elif v:
                edge = y < 2 or col < 2 or y > 20 or col > 21
                p.out[y][x] = START['gold'] + (3 if y > 20 or col > 21 else 5 if edge else 7 - (y > 14))
            else:
                p.out[y][x] = START[faces[k % 11]] + max(0, 3 - y // 8) if 1 < y < 22 and 1 < col < 22 else 0
    return p


def balloon(address, wide, rows):
    p = Picture(0, bitmap(address, wide, rows))
    for y in range(p.h):
        for x in range(p.w):
            if p.p[y][x]:
                p.out[y][x] = FRONT + (0 if y < p.h - 6 else 1)
            else:
                near = any(p.at(x + a, y + b) for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)))
                p.out[y][x] = FRONT + 2 if near else CLEAR
    return p


def font(count):
    rows = bitmap(0x9DEE, 1, 6 * count)
    p = Picture(0, rows)
    for y, r in enumerate(rows):
        for x, v in enumerate(r):
            p.out[y][x] = CLEAR if v or x > 5 else FRONT + (2 if y % 6 < 3 else 3)
    return p


# --- the loading screen ------------------------------------------------------

LOADING = {
    0: '000 000 000 001 001 111 112 222', 1: '001 002 003 004 015 126 237 357', 2: '100 200 300 400 500 610 721 743',
    3: '101 202 303 404 514 625 736 757', 4: '010 020 030 131 141 252 363 575', 5: '011 022 023 034 145 256 366 477',
    6: '210 320 430 540 650 761 773 775', 7: '222 333 444 555 665 666 776 777',
}


def loading_palette():
    out = [colour(c) for k in range(8) for c in LOADING[k].split()]
    skin = [colour(c) for c in dict(RAMPS)['skin'].split()]
    coat = [colour(c) for c in dict(RAMPS)['hat'].split()]
    out += skin + coat
    out += [(0, 0, 0)] * (256 - len(out))
    out[CLEAR] = (7, 0, 7)
    return out


def loading():
    """The original's pixels, with light and shade in the colour of each cell."""
    def pix(x, y):
        return MEM[0x4000 | (y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - (x & 7)) & 1
    rows = [[pix(x, y) for x in range(256)] for y in range(192)]
    col = [[0] * 256 for _ in range(192)]
    for y in range(192):
        for x in range(256):
            a = MEM[0x5800 + (y >> 3) * 32 + (x >> 3)]
            col[y][x] = a & 7 if rows[y][x] else a >> 3 & 7
    p = Picture(0, rows)
    for y in range(192):
        for x in range(256):
            c = col[y][x]
            if c == 0:
                p.out[y][x] = 0
                continue
            same = [col[b][a] == c for a, b in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)) if 0 <= a < 256 and 0 <= b < 192]
            n = sum(same)
            s = 5
            if y and col[y - 1][x] != c:
                s += 1
            if y < 191 and col[y + 1][x] != c:
                s -= 2
            if n <= 1:
                s = 3
            if c in (1, 2, 4) and n == 4:
                s = 4 if y % 48 < 24 else 5
            base = c * 8
            # The faces and the hands: magenta and yellow in the middle of the picture.
            p.out[y][x] = base + max(1, min(7, s))
    return p
