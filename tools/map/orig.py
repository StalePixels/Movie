#!/usr/bin/env python3
"""Memory as the original game has it when it starts, read from the TZX.

LOADED is 64K as the loader leaves it, and MEM is 64K after the moves of the
first code. SRC has the offset in the file of each byte
of MEM, or -1 for a byte that the file does not have.
"""
import os
import struct
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'build', 'map')
with open(os.path.join(ROOT, 'original', 'Movie.tzx'), 'rb') as _f:
    TZX = _f.read()

# Offset in the file, length, address.
SCREEN = (1983, 6912, 0x4000)
GAME = (8895, 41728, 0x5D00)
BOOT, START = 0xB9AD, 0xE000

LOADED = bytearray(65536)
LOADED_SRC = [-1] * 65536
for _offset, _length, _address in (SCREEN, GAME):
    LOADED[_address:_address + _length] = TZX[_offset:_offset + _length]
    LOADED_SRC[_address:_address + _length] = range(_offset, _offset + _length)
MEM = bytearray(LOADED)
SRC = list(LOADED_SRC)

# What the code at BOOT does before it goes to START.
for _to, _from, _length in ((0x5B00, 0x5DE0, 0x2721), (0x8400, 0x8500, 0x1100)):
    for _i in range(_length):
        MEM[_to + _i], SRC[_to + _i] = MEM[_from + _i], SRC[_from + _i]


def png(path, rows, scale=1):
    """Writes rows of (r, g, b) pixels."""
    raw = b''
    for row in rows:
        raw += (b'\0' + b''.join(bytes(p) * scale for p in row)) * scale

    def chunk(kind, body):
        return struct.pack('>I', len(body)) + kind + body + struct.pack('>I', zlib.crc32(kind + body))
    head = struct.pack('>IIBBBBB', len(rows[0]) * scale, len(rows) * scale, 8, 2, 0, 0, 0)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', head) + chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))


def colour(attr, ink):
    c = attr & 7 if ink else attr >> 3 & 7
    level = 255 if attr & 64 else 205
    return tuple(level if c & bit else 0 for bit in (2, 4, 1))


def screen_rows(screen):
    return [[colour(screen[6144 + (y >> 3) * 32 + (x >> 3)],
                    screen[(y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2 | x >> 3] >> (7 - (x & 7)) & 1)
             for x in range(256)] for y in range(192)]


if __name__ == '__main__':
    import sys
    with open(sys.argv[1], 'wb') as _f:
        _f.write(MEM)
