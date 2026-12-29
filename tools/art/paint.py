"""Paints a picture of the original: each pixel keeps its place, and gets a
colour from a ramp. A rule says which ramp a part of the picture has.

A dark pixel is a line. Pixels that are dark and light in turn are a grey of the
original, and get one flat colour between them."""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(1, os.path.join(os.path.dirname(HERE), 'map'))
from palette import CLEAR, FIRST, ROOM_FIRST  # noqa: E402
from graphics import pixels  # noqa: E402

START = dict(FIRST, **ROOM_FIRST)
START = {k: v for k, v in START.items()}


class Picture:
    def __init__(self, n, rows=None):
        self.n = n
        self.p = rows or pixels(n)
        self.h, self.w = len(self.p), len(self.p[0])
        self.out = [[CLEAR if v is None else None for v in r] for r in self.p]

    def at(self, x, y):
        return self.p[y][x] if 0 <= x < self.w and 0 <= y < self.h else None

    def light(self, x, y):
        """The share of light pixels round here, 0 to 1."""
        s = n = 0
        for dy in (-1, 0, 1):
            for dx in (-1, 0, 1):
                v = self.at(x + dx, y + dy)
                if v is not None:
                    k = 2 if dx == 0 or dy == 0 else 1
                    s += v * k
                    n += k
        return s / n if n else 0

    def is_grey(self, x, y):
        """Dark and light in turn, as in a chessboard or in rows of dots."""
        v = self.at(x, y)
        side = [self.at(x + d, y) for d in (-1, 1)] + [self.at(x, y + d) for d in (-1, 1)]
        side = [s for s in side if s is not None]
        corner = [self.at(x + a, y + b) for a in (-1, 1) for b in (-1, 1)]
        corner = [c for c in corner if c is not None]
        return len(side) >= 3 and sum(s != v for s in side) >= len(side) - 1 and len(corner) >= 3 and sum(c == v for c in corner) >= len(corner) - 1

    def step(self, x, y, dark=1, mid=3, light=5):
        """How light a pixel is, as a step of a ramp."""
        v = self.p[y][x]
        near = any(self.is_grey(x + dx, y + dy) for dx, dy in ((0, 0), (-1, 0), (1, 0), (0, -1), (0, 1)) if self.at(x + dx, y + dy) is not None)
        if self.is_grey(x, y) or (near and v and self.light(x, y) < .7):
            return mid
        if not v:
            return dark if self.light(x, y) > .2 else max(0, dark - 1)
        up, left = self.at(x, y - 1), self.at(x - 1, y)
        right, down = self.at(x + 1, y), self.at(x, y + 1)
        s = light
        if up in (0, None) and left in (0, None) or up in (0, None) and right == 1:
            s += 1              # an upper edge catches the light
        if down in (0, None) and up == 1:
            s -= 1
        if right in (0, None) and left == 1:
            s -= 1
        return max(0, min(7, s))

    def fill(self, ramp, where=None, dark=1, mid=3, light=5):
        for y in range(self.h):
            for x in range(self.w):
                if self.p[y][x] is None or self.out[y][x] is not None and where is None:
                    continue
                if where is None or where(x, y):
                    self.out[y][x] = START[ramp] + self.step(x, y, dark, mid, light)

    def dot(self, x, y, index):
        if self.at(x, y) is not None:
            self.out[y][x] = index

    def patches(self, value=1):
        """The areas of one value that hang together: lists of (x, y)."""
        seen, out = set(), []
        for y in range(self.h):
            for x in range(self.w):
                if self.p[y][x] != value or (x, y) in seen:
                    continue
                todo, area = [(x, y)], []
                seen.add((x, y))
                while todo:
                    a, b = todo.pop()
                    area.append((a, b))
                    for c, d in ((a + 1, b), (a - 1, b), (a, b + 1), (a, b - 1)):
                        if self.at(c, d) == value and (c, d) not in seen:
                            seen.add((c, d))
                            todo.append((c, d))
                out.append(area)
        return out
