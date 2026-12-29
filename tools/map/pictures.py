#!/usr/bin/env python3
"""Writes gfx/pictures.json and src/view/strips.h from the original's tables.

Change the tables here, not there. The region has the memory of the running
game from 0x4000 on, so an address of the original is an address there."""
import json
import os
import sys

sys.dont_write_bytecode = True
from graphics import parts  # noqa: E402
from orig import ROOT  # noqa: E402
from used import strips  # noqa: E402

PAGE_ORIG, PAGE_PICS = 48, 54
out, found = strips()


def group_of(i):
    n = min(n for n, l in found.items() for p in l if p[2] == i)
    return 'people' if n < 0xA4 else 'wall' if 0xE2 <= n <= 0xE5 or 0xE9 <= n <= 0xED else 'thing'


pictures, pages, free = [], 1, 8192


def add(name, address, wide, rows, sets, kind='bitmap', **more):
    global pages, free
    size = wide * 8 * rows * more.get('count', 1)
    if size > free:
        pages, free = pages + 1, 8192
    free -= size
    pictures.append(dict({'id': name, 'region': 'game', 'address': '0x%04X' % address, 'kind': kind,
                          'width_bytes': wide, 'height': rows}, **more, sets=sets))


names = []
for i, (address, wide, rows) in enumerate(out):
    g = group_of(i)
    names.append('%s/a%04x' % (g, address))
    add(names[-1], address, wide, rows, ['common', 'room'] if g == 'wall' else ['common'])
add('panel/icons', 0x8460, 32, 24, ['common'])
add('panel/balloon', 0xD202, 8, 28, ['front'])
add('panel/tail', 0xCF44, 2, 12, ['front'])
add('panel/font', 0x9DEE, 1, 6, ['front'], 'font', count=0x2E)

table = {
    'regions': [{'name': 'game', 'page': PAGE_ORIG, 'first': '0x4000', 'pieces': [
        {'file': 1, 'offset': 1983, 'length': 6912}, {'file': 1, 'offset': 9119, 'length': 0x2721},
        {'file': 1, 'offset': 1983, 'length': 0x1DF}, {'file': 1, 'offset': 19135, 'length': 0x1100},
        {'file': 1, 'offset': 23231, 'length': 0x6B00}]}],
    'groups': [{'name': 'all', 'region': 'game', 'page': PAGE_PICS, 'pages': pages + 1, 'pictures': ['people', 'thing', 'wall', 'panel']}],
    'sets': [{'name': 'common', 'first': 0, 'count': 160}, {'name': 'room', 'first': 160, 'count': 64}, {'name': 'front', 'first': 232, 'count': 4}],
    'pictures': pictures,
    'data': [{'id': 'low', 'region': 'game', 'address': '0x4000', 'length': 0x4000}],
}
if __name__ == '__main__':
    with open(os.path.join(ROOT, 'gfx', 'pictures.json'), 'w') as f:
        f.write('{\n' + ',\n'.join(' "%s": [\n%s\n ]' % (k, ',\n'.join('  ' + json.dumps(i) for i in v)) for k, v in table.items()) + '\n}\n')
    with open(os.path.join(ROOT, 'src', 'view', 'strips.h'), 'w') as f:
        f.write('/* Written by tools/map/pictures.py. The addresses of the strips in the original,\n'
                ' * in their order: strip n is picture PIC_%s + n. */\n' % names[0].upper().replace('/', '_'))
        f.write('#define PIC_FIRST_STRIP 0\n')
        f.write('#define STRIPS %d\n/* WORKAROUND(z88dk bank-array-integer-range): z80asm warns "integer range" for an\n * index into an array of a 16K bank, so it has a pointer to it. The plain form has none. */\nstatic const uint16_t strip_at_body[STRIPS] = {\n' % len(out))
        for i in range(0, len(out), 8):
            f.write('    ' + ', '.join('0x%04X' % a for a, _, _ in out[i:i + 8]) + ',\n')
        f.write('};\nstatic const uint16_t *const strip_at = strip_at_body;\n\n/* The pictures that the game shows. */\n#define SHOWN %d\nstatic const uint8_t shown[SHOWN] = {\n' % len(found))
        k = sorted(found)
        for i in range(0, len(k), 12):
            f.write('    ' + ', '.join('0x%02X' % n for n in k[i:i + 12]) + ',\n')
        f.write('};\n')
    print(len(pictures), 'pictures in', pages, 'pages')
