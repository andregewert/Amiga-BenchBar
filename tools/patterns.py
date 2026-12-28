#!/usr/bin/env python3
"""Draw the pictures of the themes that come along: small ILBM files that can be tiled.

Usage: patterns.py <drawer>      ("make patterns" writes to themes/Patterns/)

They use few colours, so that they also work on screens with a small palette.
"""
import math
import os
import random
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


def water():
    """Soft light and dark stains, 128 * 64, eight colours."""
    rows = []
    for y in range(64):
        row = []
        for x in range(128):
            u, v = x * math.pi / 64, y * math.pi / 32
            level = math.sin(u + math.sin(v)) + math.sin(2 * v + 2 * math.cos(u)) * 0.7 + \
                math.sin(3 * u - v + math.sin(2 * u)) * 0.5
            row.append(max(0, min(7, int((level + 2.2) / 4.4 * 8))))
        rows.append(row)
    return rows


def carbon():
    """Dark carbon fibre: small steps of two diagonal threads, 8 * 8."""
    return [[(3, 2, 1, 0)[(x + y) % 4] if (x // 4 + y // 4) % 2 else (0, 1, 1, 2)[(x + y) % 4]
             for x in range(8)] for y in range(8)]


def denim():
    """Blue cotton: a steep diagonal weave with a few brighter threads, 32 * 32."""
    rng = random.Random(3)
    fade = [rng.random() for _ in range(32)]
    rows = []
    for y in range(32):
        row = []
        for x in range(32):
            level = 0 if (x + 2 * y) % 4 == 0 else 2 if (x + 2 * y) % 4 == 2 else 1
            row.append(min(3, level + (fade[x] > 0.72 and level > 0)))
        rows.append(row)
    return rows


def streaks(seed, length, levels):
    """Fine horizontal scratches as on brushed metal, 128 * 32."""
    rng = random.Random(seed)
    rows = []
    for _ in range(32):
        noise = [rng.random() for _ in range(128)]
        line = [sum(noise[(x + i) % 128] for i in range(length)) / length for x in range(128)]
        shift = rng.uniform(-0.12, 0.12)
        rows.append([max(0, min(levels - 1, int((v + shift - 0.28) / 0.44 * levels))) for v in line])
    return rows


def aluminium():
    """Bright brushed metal, 128 * 32."""
    return streaks(7, 24, 4)


def walnut():
    """Dark wood with a long grain, 128 * 64, eight colours."""
    rng = random.Random(11)
    fine = [[rng.random() for _ in range(128)] for _ in range(64)]
    rows = []
    for y in range(64):
        row = []
        for x in range(128):
            u, v = x * math.pi / 64, y * math.pi / 32
            bend = v + 0.12 * math.sin(u + 0.6) + 0.07 * math.sin(2 * u + v)
            level = 0.5 + 0.17 * math.sin(5 * bend + 0.5 * math.sin(u)) + 0.15 * math.sin(12 * bend + 1)
            level += 0.35 * (sum(fine[y][(x + i) % 128] for i in range(20)) / 20 - 0.5) * 2
            row.append(max(0, min(7, int(level * 8))))
        rows.append(row)
    return rows


def stars():
    """Night sky with small stars, 128 * 64, four colours."""
    rng = random.Random(5)
    rows = [[0] * 128 for _ in range(64)]
    for i in range(46):
        x, y = rng.randrange(128), rng.randrange(64)
        rows[y][x] = 1 if i < 26 else 2 if i < 40 else 3
        if i >= 43:
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                rows[(y + dy) % 64][(x + dx) % 128] = 1
    return rows


def linen():
    """Light cloth: single threads across and down, 16 * 16."""
    rng = random.Random(2)
    down, across = ([rng.choice((0, 0, 1)) for _ in range(16)] for _ in range(2))
    return [[1 + down[x] if (x + y) % 2 else across[y] for x in range(16)] for y in range(16)]


def marble():
    """White stone with soft grey veins, 128 * 64, eight colours."""
    rows = []
    for y in range(64):
        row = []
        for x in range(128):
            u, v = x * math.pi / 64, y * math.pi / 32
            wave = 0.35 * math.sin(u + 2 * v) + 0.22 * math.sin(3 * u - v + 1) + 0.12 * math.sin(5 * u + 4 * v) + \
                0.07 * math.sin(11 * u - 5 * v)
            strong = abs(math.sin((u + v) / 2 + wave)) * 5          # one vein across the picture
            weak = abs(math.sin((u - 2 * v) / 2 - 1.6 * wave + 1)) * 9 + 3
            cloud = 0.7 * math.sin(u - v + 2 * wave)
            row.append(max(0, min(7, int(min(strong * 2.2, weak, 7) + cloud))))
        rows.append(row)
    return rows


def dots():
    """Light ground with small dots in every other place, 12 * 12."""
    near = ((0, 0), (1, 0), (0, 1), (1, 1))
    return [[1 if (x % 12, y % 12) in near or ((x + 6) % 12, (y + 6) % 12) in near else 0
             for x in range(12)] for y in range(12)]


def grid():
    """Light grey with violet lines, as behind the ball of the Boing demo, 16 * 16."""
    return [[1 if x == 15 or y == 15 else 0 for x in range(16)] for y in range(16)]


PATTERNS = {
    'Water.iff': (water, ['1B4A6B', '205576', '256081', '2B6C8D', '327898', '3A84A3', '4390AE',
                          '4D9DB9']),
    'Weave.iff': (weave, ['23272E', '2D323B', '343A44', '3A414D']),
    'Paper.iff': (paper, ['EDEAE2', 'E0DCD0', 'F6F4EE', 'FFFFFF']),
    # dark
    'Carbon.iff': (carbon, ['15171A', '1D2024', '272B30', '343940']),
    'Denim.iff': (denim, ['22344F', '2B4163', '344D74', '456089']),
    'Stars.iff': (stars, ['10142B', '39406B', '8890BE', 'F2F0FF']),
    'Walnut.iff': (walnut, ['2E1B10', '382114', '422818', '4C2F1C', '563621', '603D26', '6A452B', '754D31']),
    # light
    'Aluminium.iff': (aluminium, ['BFC4C9', 'C8CDD1', 'D1D5D9', 'DADEE1']),
    'Dots.iff': (dots, ['F0F2F5', 'DBE1E9']),
    'Grid.iff': (grid, ['B9B9BE', '9C6BA8']),
    'Linen.iff': (linen, ['E3DCCB', 'EAE4D6', 'F1ECE1']),
    'Marble.iff': (marble, ['C3C7CC', 'CED2D6', 'D8DBDE', 'E0E3E5', 'E7E9EB', 'EDEFF0', 'F2F3F4', 'F7F8F8']),
}

if __name__ == '__main__':
    os.makedirs(sys.argv[1], exist_ok=True)
    for name, (draw, palette) in PATTERNS.items():
        write_ilbm(os.path.join(sys.argv[1], name), draw(), palette)
