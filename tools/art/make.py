#!/usr/bin/env python3
"""Paints every picture, then writes the palettes and the masks.

    python3 tools/art/make.py            all of it
    python3 tools/art/make.py --paint    the pictures only
"""
import os
import subprocess
import sys

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(1, os.path.join(os.path.dirname(HERE), 'map'))
import palette  # noqa: E402
import people  # noqa: E402
import screens  # noqa: E402
import things  # noqa: E402
from PIL import Image  # noqa: E402
from used import strips  # noqa: E402
from pictures import names  # noqa: E402

ROOT = palette.ROOT


def save(name, rows, colours):
    path = os.path.join(ROOT, 'art', name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im = Image.new('P', (len(rows[0]), len(rows)))
    im.putpalette([v for c in colours for v in c])
    im.putdata([v for r in rows for v in r])
    im.save(path)


def paint():
    out, found = strips()
    grid = [[[None] * (w * 8) for _ in range(rows)] for _, w, rows in out]
    for n in sorted(found, key=lambda k: (k not in (0x01, 0x58, 0x20, 0x77), k)):
        p = people.paint(n) if n < 0xA4 else things.paint(n)
        for top, rows, i, first in found[n]:
            for y in range(rows):
                for x in range(p.w):
                    if grid[i][first + y][x] is None and top + y < p.h:
                        grid[i][first + y][x] = p.out[top + y][x]
    colours = palette.full()
    for i, g in enumerate(grid):
        if any(v is None for r in g for v in r):
            print(names[i], 'has pixels without paint')
            g = [[0 if v is None else v for v in r] for r in g]
        save(names[i], g, colours)
    save('panel/icons', screens.icons().out, colours)
    save('panel/balloon', screens.balloon(0xD202, 8, 28).out, colours)
    save('panel/tail', screens.balloon(0xCF44, 2, 12).out, colours)
    save('panel/font', screens.font(0x2E).out, colours)
    save('loading/screen', screens.loading().out, [palette.rgb8(c) for c in screens.loading_palette()])


if __name__ == '__main__':
    palette.write_all()
    paint()
    with open(os.path.join(ROOT, 'gfx', 'palettes', 'loading.nxp'), 'wb') as f:
        f.write(palette.nxp(screens.loading_palette()))
    if '--paint' not in sys.argv:
        tool = os.path.join(ROOT, 'tools', 'masks.py')
        sys.exit(subprocess.call([sys.executable, tool, 'make']) or subprocess.call([sys.executable, tool, 'check']))
