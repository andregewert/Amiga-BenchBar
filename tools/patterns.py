#!/usr/bin/env python3
"""Draw the pictures of the themes that come along: small ILBM files that can be tiled.

Usage: patterns.py <drawer>      ("make patterns" writes to themes/Patterns/)

They use few colours, so that they also work on screens with a small palette.
"""
import os
import struct
import sys


def write_ilbm(path, rows, palette):
    """Write a picture without compression; rows are lists of colour numbers."""
    width, height = len(rows[0]), len(rows)
    depth = max(1, (len(palette) - 1).bit_length())
    words = (width + 15) // 16
    body = bytearray()
    for row in rows:
        for plane in range(depth):
            bits = 0
            for x in range(words * 16):
                bits = bits << 1 | (row[x] >> plane & 1 if x < width else 0)
            body += bits.to_bytes(words * 2, 'big')
    colors = b''.join(bytes.fromhex(c) for c in palette)
    form = b'ILBM'
    header = struct.pack('>HHhhBBBBHBBhh', width, height, 0, 0, depth, 0, 0, 0, 0, 1, 1,
                         width, height)
    for name, data in ((b'BMHD', header), (b'CMAP', colors), (b'BODY', bytes(body))):
        form += name + struct.pack('>I', len(data)) + data + b'\0' * (len(data) & 1)
    with open(path, 'wb') as f:
        f.write(b'FORM' + struct.pack('>I', len(form)) + form)


def weave():
    """Dark woven bands, alternating across and down, 16 * 16."""
    rows = []
    for y in range(16):
        row = []
        for x in range(16):
            across = (x // 8 + y // 8) % 2 == 0
            along, side = (x % 8, y % 8) if across else (y % 8, x % 8)
            if side == 7 or along == 7:
                row.append(0)
            elif side == 0:
                row.append(3)
            else:
                row.append(2 if across else 1)
        rows.append(row)
    return rows


def paper():
    """Light paper with fine diagonal lines, 16 * 16."""
    return [[1 if (x + y) % 8 == 0 else 2 if (x + y) % 8 == 1 else 0 for x in range(16)]
            for y in range(16)]


PATTERNS = {
    'Weave.iff': (weave, ['23272E', '2D323B', '343A44', '3A414D']),
    'Paper.iff': (paper, ['EDEAE2', 'E0DCD0', 'F6F4EE', 'FFFFFF']),
}

if __name__ == '__main__':
    os.makedirs(sys.argv[1], exist_ok=True)
    for name, (draw, palette) in PATTERNS.items():
        write_ilbm(os.path.join(sys.argv[1], name), draw(), palette)
