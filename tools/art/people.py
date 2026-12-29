"""The people: the hero in his coat, men in suits, and women."""
from paint import START, Picture

FRONT = {n for n in range(0x58, 0x77)} | {0x12, 0x1F, 0x3E, 0x0A, 0x29} | set(range(0x77, 0x8D))


def legs_from(p, first):
    """The row where the trousers start, from `first` on: wide dark areas."""
    for y in range(first, p.h):
        run = best = 0
        for x in range(p.w):
            run = run + 1 if p.at(x, y) == 0 else 0
            best = max(best, run)
        if best >= 3 and all(any(p.at(x, y + d) == 0 and p.at(x + 1, y + d) == 0 for x in range(p.w)) for d in (1, 2, 3) if y + d < p.h - 2):
            return y
    return p.h


def man(n):
    p = Picture(n)
    coat, hat = ('coat', 'hat') if n < 0x1F or 0x58 <= n < 0x77 else ('suit', 'grey')
    front = n in FRONT
    top = p.h - 41 if p.h > 40 else 0
    legs = legs_from(p, 27 if coat == 'coat' else 23)

    # Three rows of hat, two of face or neck, then the collar.
    p.fill(hat, lambda x, y: y < top + 4, dark=1, mid=3, light=5)
    p.fill(coat, lambda x, y: top + 4 <= y < legs, dark=1, mid=3, light=5 if coat == 'coat' else 4)
    middle = p.w // 2 if p.w == 16 else 8
    for y in (top + 4, top + 5):
        for x in range(p.w):
            if p.at(x, y) == 1 and (y == top + 4 or front and middle <= x < middle + 4):
                p.out[y][x] = START['skin' if front else 'hair'] + (5 if front else 3) - (y == top + 5)
    p.fill('trousers', lambda x, y: y >= legs, dark=2, mid=3, light=5)
    # The coat goes on beside the legs, and the shoes are leather.
    for area in p.patches(1):
        if min(y for _, y in area) < legs - 3:
            for x, y in area:
                if y >= legs and y < p.h - 3:
                    p.out[y][x] = START[coat] + p.step(x, y, 1, 3, 4)
    p.fill('leather', lambda x, y: y >= p.h - 3 and p.at(x, y) == 1, dark=1, mid=2, light=3)
    # Hands: small light areas at the end of an arm.
    for area in p.patches(1):
        ys = [y for _, y in area]
        xs = [x for x, _ in area]
        if len(area) <= 22 and top + 11 <= min(ys) and max(ys) < legs + 2 and (max(xs) >= p.w - 5 or min(xs) <= 1):
            for x, y in area:
                p.out[y][x] = START['skin'] + p.step(x, y, 1, 4, 5)
    return p


def woman(n):
    p = Picture(n)
    front = n >= 0x9A           # the others are the same woman from behind
    hair, dress = 'blonde', 'red'
    skirt = 16
    p.fill(hair, lambda x, y: y < 12, dark=1, mid=3, light=5)
    p.fill(dress, lambda x, y: 9 <= y < skirt + 6 and (y >= 12 or x > 6), dark=2, mid=3, light=5)
    p.fill('skin', lambda x, y: y >= skirt + 6, dark=1, mid=3, light=5)
    # The face looks out from the hair, then the neck and a shoulder.
    for y in range(3, 9):
        for x in range(p.w):
            if p.at(x, y) == 1 and x >= (7 if y < 7 else 9) and (not front or y > 3) and p.at(x + 1, y) is not None:
                p.out[y][x] = START['skin'] + p.step(x, y, 1, 4, 5)
    for y in range(12, skirt + 6):
        for x in range(p.w):
            if p.at(x, y) == 1 and (x <= 2 or x >= p.w - 3 or y > skirt + 3):
                p.out[y][x] = START['skin'] + p.step(x, y, 1, 3, 5)
    p.fill(dress, lambda x, y: y >= p.h - 2, dark=2, mid=3, light=4)
    return p


def paint(n):
    if 0x43 <= n <= 0x57 or n == 0x61 or 0x9A <= n < 0xA4:
        return woman(n)
    return man(n)
