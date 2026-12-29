"""The original's pictures, by the number that a thing has at +1."""
from orig import MEM, SRC

TABLE = 0xD000


def word(a):
    return MEM[a] | MEM[a + 1] << 8


def reverse(b):
    return int('{:08b}'.format(b)[::-1], 2)


def parts(n):
    """(bytes wide, height, [(top, height, image address, mask address or 0)])"""
    at = word(TABLE + 2 * n)
    head, height = MEM[at], MEM[at + 1]
    wide, kind = (head & 7) + 1, head >> 6
    if kind == 3:
        return wide, height, [(0, height, at + 2, 0)]
    if kind == 2:
        return wide, height, [(0, height, at + 2, at + 2 + wide * height)]
    if kind == 1:
        return wide, height, [(0, height, at + 4, word(at + 2))]
    out, top = [], 0
    p = at + 2
    for _ in range((head >> 4 & 3) + 1 + (head >> 3 & 1)):
        h = MEM[p]
        out.append((top, h, word(p + 1), word(p + 3)))
        top += h
        p += 5
    return wide, height, out


def pixels(n):
    """Rows of 0 dark, 1 light, None see-through."""
    wide, height, list_ = parts(n)
    rows = [[None] * (8 * wide) for _ in range(height)]
    for top, h, image, mask in list_:
        for y in range(h):
            if not 0 <= top + y < height:
                continue
            for x in range(wide):
                i = MEM[(image + y * wide + x) & 65535]
                m = reverse(MEM[(mask + y * wide + x) & 65535]) if mask else 0
                for b in range(8):
                    if i >> (7 - b) & 1:
                        rows[top + y][8 * x + b] = 1
                    elif not m >> (7 - b) & 1:
                        rows[top + y][8 * x + b] = 0
    return rows
