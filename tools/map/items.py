#!/usr/bin/env python3
"""Writes map.json: what each part of the file is. Change the tables here."""
import json
import os
import sys

sys.dont_write_bytecode = True
from dis import ENTRIES, trace  # noqa: E402
from graphics import TABLE, parts, word  # noqa: E402
from orig import BOOT, MEM, SRC, START, TZX  # noqa: E402
from used import strips  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))

# Data that the code or the tables lead to: id, address, length, what it is.
DATA = [
    ('text/rude', 0x7809, 28, 'rows of keys'), ('text/words', 0x7A0D, 0x2F3, 'the words of the game'),
    ('text/answers', 0x7630, 0x88, 'the lists of words with an answer'), ('text/phrases', 0x76B8, 0x123, 'the phrases'),
    ('text/what_is', 0x77DB, 9, 'the start of a question'), ('text/secret', 0x77E4, 10, 'the rooms with a secret word'),
    ('text/radio', 0x7939, 24, 'what the radio says'), ('text/keys', 0x72DA, 10, 'codes of the signs'),
    ('text/rooms', 0x73B0, 6, 'rooms with one answer'), ('text/you_mean', 0xC5F8, 21, 'the start of a question'),
    ('text/title', 0xEC8A, 0xB0, 'the pages of the title'), ('text/score', 0xD5A6, 27, 'the score page'),
    ('room/list', 0x5B00, 0xE5F, 'the rooms'), ('room/shift_1', 0x695F, 0x38, 'pictures that stand to the side'),
    ('room/shift_2', 0x6997, 0x50, 'the same for mirrored things'), ('room/items', 0x6A00, 253, 'the items'),
    ('room/boxes', 0x7D00, 0x200, 'the sizes of things'), ('room/doors', 0x7F00, 0xB5, 'the sets of doors'),
    ('room/corners', 0x7FC0, 0x40, 'the sizes of rooms'), ('room/lists', 0x5F00, 0, 'lists that rooms share'),
    ('room/ways', 0xA01B, 0x8C, 'the exceptions of the grid'), ('room/spots', 0xB846, 0x100, 'places on the floor'),
    ('room/girl_1', 0x9352, 0x40, 'where the first girl goes'), ('room/girl_2', 0x9392, 0x40, 'where the second girl goes'),
    ('room/story', 0x72F8, 0x25, 'what happens in which room'), ('room/heavy', 0x962E, 6, 'things that are slow'),
    ('room/people', 0xB4AF, 8, 'the characters'), ('room/flash', 0x9CF2, 7, 'things that blink'), ('room/patrol', 0x87EA, 4, 'things that go to and fro'),
    ('people/steps', 0xE003, 0x6E, 'the animations'), ('people/turns', 0xCED6, 8, 'the turns'),
    ('people/hard', 0xE071, 9, 'things that act by themselves'), ('people/goals', 0xEA93, 0x28, 'signs, ways, and the start of the girls'),
    ('people/dying', 0xF7D2, 30, 'the pictures of who dies'), ('people/blink', 0xF7BD, 21, 'times and pictures of things that blink'),
    ('people/tables', 0xF770, 0x3E, 'the code of each act'), ('people/bang', 0xFF7E, 18, 'the pictures of the bomb'),
    ('people/first', 0x8100, 0x120, 'the first things, as the tape has them'), ('people/contact', 0xE44A, 10, 'how a contact at a door ends'),
    ('people/choice_1', 0xE897, 8, 'the code of a choice'), ('people/choice_2', 0xE8C3, 8, 'the code of a choice'),
    ('people/choice_3', 0xE96F, 8, 'the code of a choice'), ('text/chance', 0xEA34, 8, 'phrases by chance'),
    ('people/pockets', 0xFC2E, 8, 'the pockets, and the places of their mark'), ('room/seen', 0xD703, 32, 'a bit for each room'),
    ('text/names', 0x79DB, 50, 'lists of word pairs'),
    ('panel/icons', 0x8460, 768, 'the panel'), ('panel/arrow', 0x8750, 0x88, 'the arrow'), ('panel/places', 0x8821, 20, 'what the icons do'),
    ('panel/balloon', 0xD200, 226, 'the balloon'), ('panel/tail', 0xCF42, 26, 'its tail'), ('panel/font', 0x9DEE, 0x114, 'the letters'),
    ('panel/shots', 0xB0F6, 0x22, 'the shots in the gun'), ('picture/table', TABLE, 0x200, 'the addresses of the pictures'),
    ('picture/order', 0xF6BE, 27, 'which of two things is drawn first'), ('picture/reverse', 0x8000, 256, 'each byte from right to left'),
]

items, taken = [], set()


def add(id_, address, length, **more):
    """An item, in as many pieces as its bytes have in the file."""
    pieces = []
    for a in range(address, address + length):
        o = SRC[a]
        if o < 0:
            sys.exit('%s: %04X is not in the file' % (id_, a))
        taken.add(o)
        if pieces and sum(pieces[-1]) == o:
            pieces[-1][1] += 1
        else:
            pieces.append([o, 1])
    items.append(dict({'id': id_, 'pieces': [{'file': 1, 'offset': o, 'length': n} for o, n in pieces], 'address': '0x%04X' % address}, **more))


def build():
    items.append({'id': 'tape/loader', 'kind': 'tape', 'pieces': [{'file': 1, 'offset': 0, 'length': 1983}]})
    items.append({'id': 'tape/end', 'kind': 'tape', 'pieces': [{'file': 1, 'offset': 1983 + 48640, 'length': len(TZX) - 1983 - 48640}]})
    add('loading/screen', 0x4000, 6912, kind='screen')
    for id_, address, length, what in DATA:
        if length:
            add(id_, address, length, kind='data', what=what)
    out, found = strips()
    masks = {}
    for n in found:
        wide, _, list_ = parts(n)
        at = word(TABLE + 2 * n)
        form = MEM[at] >> 6
        add('head/p%02x' % n, at, (4 if form == 1 else 2) if form else 2 + 5 * len(list_), kind='data', what='the head of a picture')
        for _, rows, _, mask in list_:
            if mask:
                masks[mask, wide] = max(rows, masks.get((mask, wide), 0))
    for a, wide, rows in out:
        add('picture/a%04x' % a, a, wide * rows, kind='bitmap', width_bytes=wide, height=rows)
    for (a, wide), rows in sorted(masks.items()):
        add('mask/a%04x' % a, a, wide * rows, kind='bitmap', width_bytes=wide, height=rows, reversed=True)
    code, _, _ = trace([BOOT, START] + ENTRIES)
    start = end = None
    for pc in sorted(code) + [0x20000]:
        if pc != end and start is not None:
            add('code/c%04x' % start, start, end - start, kind='code')
            start = None
        if pc < 0x10000:
            if start is None or pc > end:
                start = pc
            end = pc + code[pc][0]


if __name__ == '__main__':
    build()
    with open(os.path.join(HERE, 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(json.dumps(i) for i in items) + '\n]\n')
    print(len(items), 'items')
