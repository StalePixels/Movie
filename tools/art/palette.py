#!/usr/bin/env python3
"""The palettes: ramps of colours, each from dark to light.

A colour is three digits, the levels 0 to 7 of red, green and blue. `common`
has the indexes 0 to 159, `room` 160 to 223: the walls and floors of a room get
their colours when it shows (rooms())."""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CLEAR = 227

RAMPS = [
    ('grey', '000 111 222 333 444 555 666 777'),
    ('coat', '110 210 321 431 542 653 764 775'),
    ('hat', '100 110 211 321 432 543 654 765'),
    ('skin', '200 311 421 532 643 754 765 776'),
    ('suit', '001 002 112 113 224 335 446 557'),
    ('trousers', '000 001 011 112 122 223 334 445'),
    ('hair', '100 200 310 420 530 641 752 763'),
    ('blonde', '210 310 420 531 641 752 763 775'),
    ('red', '100 200 300 400 500 611 722 744'),
    ('wood', '100 200 210 310 420 531 642 753'),
    ('oak', '110 210 320 430 541 652 763 774'),
    ('green', '000 010 020 031 141 252 363 575'),
    ('steel', '001 112 122 233 344 455 566 677'),
    ('gold', '200 210 320 430 540 650 762 775'),
    ('blue', '001 002 013 024 035 146 257 467'),
    ('white', '222 333 443 554 555 665 776 777'),
    ('teal', '000 011 012 023 034 145 256 477'),
    ('leather', '100 200 210 311 411 522 633 744'),
]
FIRST = {name: 8 * i for i, (name, _) in enumerate(RAMPS)}
# Single colours after the ramps.
SINGLE = ['770', '700', '070', '077', '707', '740', '777', '000', '004', '500', '262', '365', '430', '666', '333', '111']
YELLOW, RED, GREEN, CYAN, MAGENTA, ORANGE, WHITE, BLACK = range(144, 152)

# The parts of a room, 8 each from 160 on.
ROOM = ['wall', 'pattern', 'wall_r', 'pattern_r', 'floor', 'floor_2', 'frame', 'edge']
ROOM_FIRST = {name: 160 + 8 * i for i, name in enumerate(ROOM)}


def colour(t):
    return tuple(int(c) for c in t)


def common():
    out = [colour(c) for _, r in RAMPS for c in r.split()] + [colour(c) for c in SINGLE]
    assert len(out) == 160
    return out


# For each of the Spectrum's colours that rooms have: ten steps for the walls,
# eight for the floor, and eight for the wood of the doors.
SCHEMES = {
    3: ('101 201 312 413 524 635 746 757 767 777', '100 101 201 312 423 534 645 756', '100 200 210 311 421 532 643 765'),
    4: ('010 020 131 242 353 464 565 676 777 777', '000 110 210 320 431 542 653 764', '000 100 210 310 421 531 642 764'),
    5: ('001 012 023 134 245 356 467 577 677 777', '000 001 112 223 334 445 556 667', '100 210 211 321 432 543 654 776'),
    6: ('100 210 320 430 541 652 763 774 775 777', '000 100 200 300 411 522 633 754', '000 100 200 210 310 421 532 753'),
    7: ('100 211 321 432 543 654 765 776 777 777', '000 100 210 310 421 532 643 754', '100 200 210 310 420 531 642 764'),
}
BRICKS = '100 200 311 421 532 643 754 765 776 777'
STREET = '000 111 111 222 333 444 555 666'
PAPERS = 5      # panels, dots, flowers, bricks, plain


def room(c, paper):
    """The 64 colours of a room: c 3 to 7, paper 0 to 4."""
    walls, floor, frame = SCHEMES[c]
    if paper == 3:
        walls, floor = BRICKS, STREET
    walls, floor = [colour(v) for v in walls.split()], [colour(v) for v in floor.split()]
    # The left wall is in the shade, and the pattern is a step lighter.
    out = walls[0:8] + walls[1:9] + walls[1:9] + walls[2:10]
    out += floor + [floor[0]] + floor[:7]
    out += [colour(v) for v in frame.split()]
    out += [(0, 0, 0)] + floor[:7]
    return out


def front():
    """The balloon: paper, its shade, line and letters."""
    return [colour(c) for c in ('777', '665', '001', '112')]


def nxp(colours):
    return b''.join(bytes([r << 5 | g << 2 | b >> 1, b & 1]) for r, g, b in colours)


def rgb8(c):
    return tuple(v * 255 // 7 for v in c)


def full(c=7, paper=1):
    """All 256 colours for a PNG, as 8-bit triples."""
    p = common() + room(c, paper)
    p += [(0, 0, 0)] * (256 - len(p))
    p[CLEAR] = (7, 0, 7)
    p[232:236] = front()
    return [rgb8(v) for v in p]


def write_all():
    folder = os.path.join(ROOT, 'gfx', 'palettes')
    os.makedirs(folder, exist_ok=True)
    with open(os.path.join(folder, 'common.nxp'), 'wb') as f:
        f.write(nxp(common()))
    with open(os.path.join(folder, 'front.nxp'), 'wb') as f:
        f.write(nxp(front()))
    with open(os.path.join(folder, 'room.nxp'), 'wb') as f:
        f.write(nxp(room(7, 1)))
    with open(os.path.join(ROOT, 'src', 'rooms', 'rooms.pal'), 'wb') as f:
        for c in range(3, 8):
            for paper in range(PAPERS):
                f.write(nxp(room(c, paper)))
