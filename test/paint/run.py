#!/usr/bin/env python3
"""Paints rooms on this computer and puts them on one sheet: run.py OUT.png ROOM...

It needs Pillow, a C compiler, the original in original/ and the PNGs in art/."""
import os
import subprocess
import sys

sys.dont_write_bytecode = True
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path[:0] = [os.path.join(ROOT, 'tools', d) for d in ('art', 'map')]
import palette  # noqa: E402
from PIL import Image  # noqa: E402
from orig import MEM  # noqa: E402
from pictures import names  # noqa: E402
from used import strips  # noqa: E402

tmp = os.path.join(ROOT, 'build', 'test')
os.makedirs(tmp, exist_ok=True)
with open(os.path.join(tmp, 'mem.bin'), 'wb') as f:
    f.write(MEM)
out, found = strips()
art = [Image.open(os.path.join(ROOT, 'art', n + '.png')) for n in names]
with open(os.path.join(tmp, 'pics.bin'), 'wb') as f:
    for n in range(256):
        rows = b''.join(art[i].crop((0, first, art[i].width, first + r)).tobytes() for _, r, i, first in found.get(n, []))
        w = art[found[n][0][2]].width if n in found else 0
        f.write(bytes([w, len(rows) // w if w else 0]) + rows)
S = os.path.join(ROOT, 'src')
subprocess.check_call(['cc', '-O1', '-w', '-DHOST', '-std=gnu99', '-I' + os.path.join(ROOT, 'test/paint/stub'), '-I' + S, '-o', os.path.join(tmp, 'rooms'),
                       os.path.join(ROOT, 'test/paint/rooms.c'), os.path.join(S, 'view/paint.c'), os.path.join(S, 'game/state.c'), os.path.join(S, 'game/common.c'), os.path.join(S, 'words/words.c'), os.path.join(S, 'words/mind.c')]
                      + [os.path.join(S, 'rules', n) for n in sorted(os.listdir(os.path.join(S, 'rules'))) if n.endswith('.c')])
subprocess.check_call([os.path.join(tmp, 'rooms'), os.path.join(tmp, 'mem.bin'), os.path.join(tmp, 'pics.bin'), os.path.join(tmp, 'rooms.raw')] + sys.argv[2:])
raw = open(os.path.join(tmp, 'rooms.raw'), 'rb').read()
size, n = 2 + 192 * 256, len(sys.argv) - 2
across = 1 if n == 1 else 2 if n < 5 else 4
sheet = Image.new('RGB', (across * 260, (n + across - 1) // across * 172), (90, 0, 90))
for k in range(n):
    r = raw[k * size:(k + 1) * size]
    im = Image.frombytes('P', (256, 192), r[2:])
    im.putpalette([v for c in palette.full(max(3, r[0]), min(4, r[1])) for v in c])
    sheet.paste(im.convert('RGB').crop((0, 0, 256, 168)), (k % across * 260, k // across * 172))
sheet.save(sys.argv[1])
