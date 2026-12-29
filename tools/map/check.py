#!/usr/bin/env python3
"""Decodes every item of map.json, and lists the parts of the file in no item.

It writes pictures and texts to build/map/. It stops when an item is outside the
file, when a pointer leads to no item, or when a list does not end where it
must."""
import json
import os
import sys

sys.dont_write_bytecode = True
from graphics import TABLE, parts, pixels, word  # noqa: E402
from orig import MEM, OUT, SRC, TZX, png, screen_rows  # noqa: E402
from rooms import ROOMS, WALLS, head, record  # noqa: E402
from used import NOTHING, strips  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
SIGNS = {3: ' ', 0x1E: '.', 0x1F: ',', 0x20: '?', 0x21: '!', 0x22: "'"}
COLOURS = {None: (70, 0, 90), 0: (0, 0, 0), 1: (255, 255, 255)}


def text(codes):
    return ''.join(SIGNS.get(c & 127, chr((c & 127) + 0x3D) if 4 <= c & 127 <= 0x1D else str((c & 127) - 0x23) if c & 127 > 0x22 else '|') for c in codes)


def fail(*a):
    sys.exit(' '.join(str(v) for v in a))


with open(os.path.join(HERE, 'map.json')) as f:
    ITEMS = json.load(f)
used = bytearray(len(TZX))
starts = {}
for i in ITEMS:
    for p in i['pieces']:
        if p['offset'] < 0 or p['offset'] + p['length'] > len(TZX):
            fail(i['id'], 'is outside the file')
        for o in range(p['offset'], p['offset'] + p['length']):
            used[o] = 1
    if 'address' in i:
        a = int(i['address'], 16)
        starts.setdefault(a, []).append(i)
        if SRC[a] != i['pieces'][0]['offset']:
            fail(i['id'], 'has another place than its address')

# Pictures: each part must be in a strip, and each strip an item.
os.makedirs(os.path.join(OUT, 'pictures'), exist_ok=True)
out, found = strips()
for n, list_ in found.items():
    if len(list_) != len(parts(n)[2]):
        fail('picture %02x' % n, 'has a part in no strip')
    png(os.path.join(OUT, 'pictures', 'p%02x.png' % n), [[COLOURS[v] for v in r] for r in pixels(n)], 4)
for a, _, _ in out:
    if not any(i['kind'] == 'bitmap' for i in starts.get(a, [])):
        fail('strip %04x' % a, 'is no item')
png(os.path.join(OUT, 'loading.png'), screen_rows(MEM[0x4000:0x5B00]), 2)

# Rooms: 256 records, one after the other, up to the next table.
at = ROOMS
for n in range(256):
    at += MEM[at]
if MEM[at] != 0:
    fail('the rooms do not end at %04x' % at)
print('256 rooms, to %04x' % at)
sets = {(record(ROOMS, n)[1][0] & 31) ^ (32 if len(record(ROOMS, n)[1]) > 1 and record(ROOMS, n)[1][1] & 16 else 0) for n in range(1, 256)}
if max(sets) > 37:
    fail('a room has no set of doors', max(sets))
a = 0xA01C
ways = 0
while MEM[a]:
    a, ways = a + 3, ways + 1
print(ways, 'exceptions of the grid')

# Texts.
with open(os.path.join(OUT, 'texts.txt'), 'w') as f:
    words, w = [], None
    for a in range(0x7A0E, 0x7D00):
        if MEM[a] & 128:
            words.append(w) if w else None
            w = ''
        if w is not None:
            w += text([MEM[a]])
    words.append(w)
    f.write('\n'.join('%02x %s' % v for v in enumerate(words)) + '\n\n')
    a, n = 0x76B8, 1
    while a < 0x77DB:
        s = ''
        while MEM[a] & 0xC0 != 0xC0:
            v = MEM[a]
            if v < 128:
                if v >= len(words):
                    fail('phrase %02x' % n, 'has no word %02x' % v)
                s += words[v] + ' '
            else:
                s = (s.rstrip() + ', ' if v & 32 else s) + ' ' * (v & 31)
            a += 1
        f.write('%02x %s%s\n' % (n, s.rstrip(), text([MEM[0xEA92 + (MEM[a] & 7)]]) if MEM[a] & 7 else ''))
        a, n = a + 1, n + 1
    if a != 0x77DB:
        fail('the phrases do not end at 77DB but at %04x' % a)
    for p in range(8):
        f.write(text(MEM[0xEC8A + 27 * p:0xEC8A + 27 * p + 27]) + '\n')
print(len(words), 'words,', n - 1, 'phrases')
# Every picture that an animation can show for a man must be there. A woman has
# no pictures for some acts, and never does them. Nor does a man in a suit take
# things: NOTHING has those numbers.
for a in range(0xE003, 0xE070):
    for base in (0, 0x1F):
        if (MEM[a] & 127) + base not in found and (MEM[a] & 127) + base not in NOTHING and word(TABLE + 2 * ((MEM[a] & 127) + base)) >= 0x5B00:
            fail('the picture %02x of an animation is not in the list' % ((MEM[a] & 127) + base))
print(len(ITEMS), 'items')

print('in no item:')
back = {o: a for a, o in enumerate(SRC) if o >= 0}
start = None
for o in range(len(TZX) + 1):
    free = o < len(TZX) and not used[o]
    if free and start is None:
        start = o
    if not free and start is not None:
        zero = not any(TZX[start:o])
        a = back.get(start)
        print('  %5d:%-5d %s%s' % (start, o - start, 'at %04X' % a if a is not None else 'not in memory', ', all 0' if zero else ''))
        start = None
