"""The original's rooms: from the packed list at 0x5B00 to the things in a room."""
from orig import MEM

ROOMS, WALLS, SIZES, SPOTS, BOXES = 0x5B00, 0x7F00, 0x7FC0, 0xB846, 0x7D00
WINDOWS = (0xF9 - 1, 0xF5, 0xE1, 0xA8)


def record(at, n):
    """The bytes of record n, without the length."""
    for _ in range(n):
        at += MEM[at]
    return at, MEM[at + 1:at + MEM[at]]


def box(n):
    """Half sizes (x, y, h) of picture n."""
    v = MEM[BOXES + 2 * n] | MEM[BOXES + 2 * n + 1] << 8
    return v & 31, v >> 5 & 31, v >> 10


def spot(n):
    """A place in one byte: (x, y)."""
    a, b = MEM[SPOTS + 2 * n], MEM[SPOTS + 2 * n + 1]
    return (a & 63) * 2 + 64, ((b << 2 | a >> 6) & 63) * 2 + 64


def head(n):
    at, body = record(ROOMS, n)
    walls = (body[0] & 31) ^ (32 if len(body) > 1 and body[1] & 16 else 0)
    _, w = record(WALLS, walls)
    left, right, far_x, far_y = MEM[SIZES + 4 * (w[1] & 15):SIZES + 4 * (w[1] & 15) + 4]
    return {'colour': body[0] >> 5, 'open': w[0] & 15, 'paper': (w[1] >> 4 & 7) + 0xE9, 'plain': w[1] >> 7,
            'left': left, 'right': right + (2 if n >= 0xFC else 0), 'x': far_x, 'y': far_y, 'doors': list(w[2:]), 'body': body}
