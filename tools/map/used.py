"""The pictures that the game can show, and the strips of the file that they are
made of. A strip is one bitmap: pictures of people share heads and legs."""
from orig import MEM
from graphics import TABLE, parts, word
from rooms import record, ROOMS

# Bytes of code or nothing: numbers that no one can reach.
NOTHING = {0x00, 0x51, 0x52, 0x53, 0x54, 0x56, 0x57, 0x8F, 0x92, 0x93, 0xAE, 0xCF}
BASES = (0x00, 0x1F, 0x42)          # a man in a coat, a man in a suit, a woman


def people():
    steps = {MEM[a] & 127 for a in range(0xE003, 0xE070)} | {0x01, 0x58} | {MEM[a] & 63 for a in range(0xCED6, 0xCEDE)}
    return {b + s for b in BASES for s in steps if b + s < 0xA4}


def in_rooms():
    out = set()

    def walk(p, end, moves):
        while p < end:
            if MEM[p] == 0xFF:
                q = word(p + 1)
                walk(q, q + MEM[p + 3], 0)
                p += 4
                continue
            out.add(MEM[p])
            p += 4 if moves > 0 or MEM[p + 1] & 1 else 2
            moves -= 1
    for n in range(1, 256):
        at, body = record(ROOMS, n)
        end = at + MEM[at]
        p = at + 2
        if p >= end:
            continue
        n_moves = MEM[p] & 15
        p += (MEM[p] >> 5) + 2
        for _ in range(n_moves):
            p += 3 if MEM[p] & 1 else 1
        walk(p, end, n_moves)
    return {n for n in out if n >= 0xA4}


def pictures():
    others = {MEM[a] for a in range(0xF7C4, 0xF7D2)} | {MEM[a] for a in range(0xFF7E, 0xFF90)}
    others |= {MEM[0x6A00 + 11 * i] for i in range(23)} | {0xAD, 0xE2, 0xE3, 0xE4, 0xE5, 0xE9, 0xEA, 0xEB, 0xEC, 0xED}
    return sorted(n for n in people() | in_rooms() | others if n not in NOTHING and word(TABLE + 2 * n) >= 0x5B00)


def strips():
    """[(address, bytes wide, rows)], and {picture: [(top, rows, strip, row in the strip)]}."""
    all_, found = [], {}
    for n in pictures():
        wide, _, list_ = parts(n)
        for _, rows, image, _ in list_:
            all_.append((wide, image, rows))
    out = []
    for wide, image, rows in sorted(all_):
        if out:
            w, a, r = out[-1]
            if w == wide and image <= a + w * r and (image - a) % w == 0 and image != a + w * r:
                out[-1] = (w, a, max(r, (image - a) // w + rows))
                continue
        out.append((wide, image, rows))
    out = sorted((a, w, r) for w, a, r in out)
    for n in pictures():
        wide, _, list_ = parts(n)
        found[n] = []
        for top, rows, image, _ in list_:
            for i, (a, w, r) in enumerate(out):
                if w == wide and a <= image < a + w * r and (image - a) % w == 0:
                    found[n].append((top, rows, i, (image - a) // w))
                    break
    return out, found
