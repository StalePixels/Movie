"""The furniture and all other things of the rooms."""
from palette import CLEAR, GREEN, ORANGE, YELLOW
from paint import START, Picture


def painter(ramp, *more, dark=1, mid=3, light=5):
    """One ramp for all, then parts: (ramp, where, dark, mid, light)."""
    def run(n):
        p = Picture(n)
        for part in more:
            p.fill(part[0], part[1], *(part[2:] or (dark, mid, light)))
        p.fill(ramp, None, dark, mid, light)
        return p
    return run


def armour(n):
    p = Picture(n)
    p.fill('red', lambda x, y: y < 2)
    p.fill('steel', None, 1, 3, 6)
    for x, y in ((5, 4), (6, 4), (7, 4), (8, 4), (9, 4)):
        if p.at(x, y) == 0:
            p.out[y][x] = START['steel']
    return p


def cat(n):
    p = Picture(n)
    p.fill('grey', None, 1, 3, 4)
    for x in range(p.w):
        for y in range(2, 8):
            if p.at(x, y) == 0 and p.at(x - 1, y) == 1 and p.at(x + 1, y) == 1:
                p.out[y][x] = GREEN
    return p


def bang(n):
    p = Picture(n)
    p.fill('gold', lambda x, y: y < 5, 1, 3, 7)
    p.fill('gold', lambda x, y: 5 <= y < 9, 1, 3, 5)
    p.fill('red', None, 1, 3, 5)
    return p


def smoke(n):
    p = Picture(n)
    for y in range(p.h):
        for x in range(p.w):
            if p.p[y][x] is not None:
                d = abs(x - p.w // 2) + abs(y - p.h // 2)
                p.out[y][x] = START['gold'] + max(2, 7 - d // 3) if p.p[y][x] else START['grey'] + 2
    return p


def picture_frame(inner):
    """A painting: a gold frame, and colours by the row inside it."""
    def run(n):
        p = Picture(n)
        for y in range(p.h):
            xs = [x for x in range(p.w) if p.at(x, y) is not None]
            for x in xs:
                k = y + x // 2
                top = min(b + x // 2 for b in range(p.h) if p.at(x, b) is not None)
                low = max(b + x // 2 for b in range(p.h) if p.at(x, b) is not None)
                if x - min(xs) > 2 and max(xs) - x > 1 or 2 < k - top and low - k > 2:
                    if 2 < k - top and low - k > 2 and 2 < x < p.w - 3:
                        ramp = inner[min(len(inner) - 1, (k - top - 3) * len(inner) // max(1, low - top - 5))]
                        p.out[y][x] = START[ramp] + p.step(x, y, 2, 4, 6)
        p.fill('gold', None, 1, 3, 5)
        return p
    return run


def plant(pot_from):
    def run(n):
        p = Picture(n)
        p.fill('red', lambda x, y: y >= pot_from, 1, 2, 4)
        p.fill('green', None, 1, 4, 6)
        return p
    return run


def candles(n):
    p = Picture(n)
    for y in range(p.h):
        for x in range(p.w):
            if p.at(x, y) == 1 and y < 3:
                p.out[y][x] = ORANGE if y else YELLOW
    p.fill('white', lambda x, y: 3 <= y < 9 and p.out[y][x] is None, 1, 3, 6)
    p.fill('gold', None, 1, 3, 5)
    return p


def bottles(n):
    p = Picture(n)
    colours = ['green', 'red', 'gold', 'blue', 'teal', 'white']
    for y in range(p.h):
        for x in range(6, p.w - 3):
            if p.at(x, y) == 1 and p.light(x, y) < .75:
                p.out[y][x] = START[colours[(x // 2) % 6]] + 5
    p.fill('wood', None, 1, 2, 5)
    return p


def clock(n):
    p = Picture(n)
    p.fill('white', lambda x, y: 3 <= y < 9 and 4 <= x < 11 and p.at(x, y) == 1, 1, 4, 6)
    p.fill('gold', lambda x, y: y >= 10 and 6 <= x < 11 and p.light(x, y) < .7, 1, 3, 5)
    p.fill('wood', None, 1, 3, 4)
    return p


def window(n):
    p = Picture(n)
    for y in range(p.h):
        for x in range(p.w):
            if p.at(x, y) == 0 and p.light(x, y) < .55 and p.at(x - 1, y) is not None and p.at(x + 1, y) is not None and p.at(x, y - 1) is not None and p.at(x, y + 1) is not None:
                k = y + x // 2
                p.out[y][x] = START['blue'] + (1 + (k > p.h * .55) + (k > p.h * .8))
                if (x * 7 + y * 13) % 29 == 0 and k < p.h * .6:
                    p.out[y][x] = START['gold'] + 6
    if n == 0xFA:
        p.fill('red', lambda x, y: p.out[y][x] is None and (x < 10 or x > 21 or y + x // 2 < 17), 1, 2, 4)
    p.fill('white', None, 1, 2, 4)
    return p


def television(n):
    p = Picture(n)
    for area in p.patches(0):
        if len(area) > 30:
            for x, y in area:
                if x > 4:
                    p.out[y][x] = START['blue'] + 2
    for y in range(3, p.h - 2):
        for x in range(5, 13):
            if p.is_grey(x, y):
                p.out[y][x] = START['teal'] + (6 if p.p[y][x] else 4)
    p.fill('wood', None, 1, 3, 4)
    return p


def radio(n):
    p = Picture(n)
    for y in range(p.h):
        for x in range(7, 14):
            if p.at(x, y) == 1 and p.light(x, y) < .72:
                p.out[y][x] = START['gold'] + 5
    p.fill('leather', None, 1, 2, 4)
    return p


def desk(ramp):
    def run(n):
        p = Picture(n)
        # Papers and a lamp on the top.
        for area in p.patches(1):
            ys = [y + x // 2 for x, y in area]
            if max(ys) < 23 and len(area) > 5:
                for x, y in area:
                    p.out[y][x] = START['white'] + p.step(x, y, 1, 4, 6)
        p.fill(ramp, None, 1, 3, 5)
        return p
    return run


def stove(n):
    p = Picture(n)
    for y in range(p.h):
        for x in range(10, 22):
            if y + x // 2 >= 23 and p.at(x, y) == 1 and p.light(x, y) < .8:
                p.out[y][x] = START['gold'] + (4 + (x + y) % 3)
    p.fill('steel', None, 1, 2, 5)
    return p


def lamp(n):
    p = Picture(n)
    p.fill('gold', lambda x, y: y < 8, 1, 4, 6)
    p.fill('steel', None, 1, 3, 5)
    return p


def bar(n):
    p = Picture(n)
    p.fill('red', lambda x, y: x > 15 and y + x // 2 > 30 and p.at(x, y) == 1, 1, 3, 5)
    p.fill('gold', lambda x, y: p.out[y][x] is None and y + x // 2 < 19, 1, 4, 5)
    p.fill('wood', None, 1, 2, 4)
    return p


def piano(n):
    p = Picture(n)
    p.fill('white', lambda x, y: 26 <= y + x // 2 < 31 and x > 7 and p.at(x, y) == 1, 1, 5, 7)
    p.fill('wood', None, 1, 2, 4)
    return p


def bird(n):
    p = Picture(n)
    p.fill('green', lambda x, y: y < 8, 1, 4, 5)
    p.fill('red', lambda x, y: 8 <= y < 19 and x > 6, 1, 3, 5)
    p.dot(9, 3, YELLOW)
    p.fill('gold', None, 1, 3, 4)
    return p


def bottle(n):
    p = Picture(n)
    p.fill('white', lambda x, y: 6 <= y < 11 and 2 < x < 6, 1, 4, 6)
    p.fill('green', None, 1, 3, 5)
    return p


def bomb(n):
    p = Picture(n)
    p.fill('gold', lambda x, y: y < 5, 1, 4, 6)
    p.fill('steel', None, 0, 2, 3)
    return p


def ball(ramp):
    return painter(ramp, dark=1, mid=3, light=5)


def head(n):
    p = Picture(n)
    p.fill('green', lambda x, y: y > 18, 1, 3, 4)
    p.fill('wood', None, 1, 2, 4)
    return p


def bust(n):
    return painter('white', dark=1, mid=3, light=5)(n)


def wall(n):
    """The paper of a wall: the lines are the pattern, the rest is the wall."""
    p = Picture(n)
    for y in range(p.h):
        for x in range(p.w):
            k = y + x // 2                  # rows that follow the wall
            v = p.p[y][x]
            s = 4 if k > 12 else 3          # it is darker under the ceiling
            if k < 8 or k >= p.h:
                p.out[y][x] = CLEAR         # above and below it is the room
                continue
            if n == 0xEC:
                p.out[y][x] = START['wall'] + 3 + ((x // 8 + k // 5) % 2) if v else START['wall'] + 1
                if v and p.at(x, y - 1) == 0:
                    p.out[y][x] += 1
            elif n == 0xEA:
                p.out[y][x] = START['wall'] + s + (1 if v and (x + 2 * y) % 8 == 0 else 0)
                if v and (k // 6) % 2 == 0 and x % 8 == 4:
                    p.out[y][x] = START['pattern'] + 4
            elif n == 0xED:
                p.out[y][x] = START['wall'] + s + (x % 8 == 0) - (x % 8 == 7)
            elif n == 0xE9:
                p.out[y][x] = START['wall'] + (5 if v else 3 if k < 40 else 2)
            else:
                p.out[y][x] = START['pattern'] + 4 if v else START['wall'] + s - 1
            if k >= p.h - 4:                # the skirting board
                p.out[y][x] = START['pattern'] + (5 if k == p.h - 4 else 3 if k < p.h - 1 else 1)
            elif k < 10:
                p.out[y][x] = START['pattern'] + (5 if k == 8 else 2)
    return p


def frame(n):
    p = Picture(n)
    p.fill('frame', None, 1, 3, 5)
    return p


PAINTERS = {
    0xA6: bomb, 0xA7: cat, 0xE1: cat, 0xA8: ball('red'), 0xF5: ball('red'), 0xAD: ball('gold'),
    0xA9: armour, 0xF8: armour, 0xAA: bang, 0xAB: bang, 0xAC: smoke, 0xAF: piano,
    0xB0: picture_frame(['blue', 'green', 'gold']), 0xB1: picture_frame(['teal', 'skin', 'suit']),
    0xB2: picture_frame(['red', 'hair', 'green']), 0xD2: picture_frame(['blue', 'white', 'green']),
    0xD3: picture_frame(['gold', 'red', 'wood']),
    0xB3: desk('wood'), 0xB4: desk('oak'), 0xB5: painter('white', dark=1, mid=3, light=5),
    0xB6: painter('steel', dark=1, light=5), 0xDC: painter('steel', dark=1, light=5),
    0xB7: stove, 0xDD: stove, 0xB8: radio, 0xDE: radio, 0xB9: window, 0xFA: window,
    0xBA: candles, 0xD6: candles, 0xBB: clock, 0xBC: clock, 0xCD: clock, 0xD8: clock,
    0xBD: painter('green', ('gold', lambda x, y: y > 9), dark=1, light=5),
    0xBE: painter('oak'), 0xBF: painter('wood'), 0xC0: painter('oak'), 0xC2: painter('wood'),
    0xC3: painter('leather'), 0xCB: painter('green'), 0xCC: painter('red'), 0xC4: painter('steel', dark=1, mid=2, light=4),
    0xC5: painter('oak', ('red', lambda x, y: y < 8)), 0xC6: television, 0xC7: television, 0xC8: television,
    0xC9: painter('leather', ('steel', lambda x, y: y > 13)), 0xCA: painter('wood'), 0xCE: painter('steel', dark=1, mid=2, light=5),
    0xD0: bust, 0xD1: painter('white', dark=1, mid=3, light=5), 0xD4: painter('wood', ('gold', lambda x, y: y < 12)),
    0xD5: painter('white', dark=1, mid=4, light=6), 0xD7: painter('steel'), 0xD9: painter('gold', ('white', lambda x, y: y < 7, 1, 4, 6)),
    0xDA: plant(22), 0xDF: bird, 0xE0: painter('red', ('blue', lambda x, y: x > 5 and y < 11)),
    0xEE: head, 0xEF: painter('oak'), 0xF0: painter('wood', ('red', lambda x, y: y > 8 and x < 9)),
    0xF1: painter('gold'), 0xF2: painter('gold'), 0xF3: painter('steel'), 0xF4: painter('leather'),
    0xF6: painter('gold', dark=1, light=6), 0xF7: painter('oak'), 0xF9: bottles, 0xFB: window, 0xFC: bar, 0xFD: bottle,
    0xE2: frame, 0xE3: frame, 0xE4: frame, 0xE5: frame,
    0xE9: wall, 0xEA: wall, 0xEB: wall, 0xEC: wall, 0xED: wall,
}


def paint(n):
    return PAINTERS[n](n)
