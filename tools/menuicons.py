#!/usr/bin/env python3
# menuicons.py - preview of the built-in 16x16 icons in src/motifs.c
#
# Copyright (c) 2026 André Gewert <agewert@ubergeek.de>, MIT License
#
# The C file holds the text pictures and their colours. Run with the name of
# a PNG file ("make motifs"); needs Pillow, the build does not.

import os, re, sys

SIZE = 16
SOURCE = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'src', 'motifs.c')


def read_motifs():
    """ the palette (letter -> RGBA), the list of (name, rows) and the same for larger ones """
    text = open(SOURCE, encoding='latin-1').read()
    palette = {'.': None}
    for letter, argb in re.findall(r"\{ '(.)', 0x([0-9A-F]{8})U \}", text):
        alpha, *rgb = bytes.fromhex(argb)
        palette[letter] = (*rgb, alpha)
    motifs, large = [], []
    for name, art in re.findall(r'/\* (\w+) \*/\n((?:    "[^"]*",?\n)+)', text):
        rows = re.findall('"([^"]*)"', art)
        size = int(re.sub(r'\D', '', name) or SIZE)     # window24: 24 pixels
        if len(rows) != size or any(len(r) != size or set(r) - set(palette) for r in rows):
            sys.exit('menuicons: %s is not %dx%d' % (name, size, size))
        (motifs if size == SIZE else large).append((name, rows))
    return palette, motifs, large


PALETTE, MOTIFS, LARGE = read_motifs()


def preview(path):
    """ all motifs, large on the grey of the menus and small on five grounds """
    from PIL import Image, ImageDraw
    big, cell, cols = 6, 116, 6
    lines = (len(MOTIFS) + cols - 1) // cols
    grounds = ((0xaa,) * 3, (0xbd,) * 3, (0x66, 0x88, 0xbb), (0xff,) * 3)
    top = lines * 128
    im = Image.new('RGB', (cols * cell, top + len(grounds) * 44 + len(LARGE) // 8 * 72 + 80), (0xaa,) * 3)
    d = ImageDraw.Draw(im, 'RGBA')      # mixes the translucent pixels

    def put(art, x, y, scale):
        for j, r in enumerate(art):
            for i, ch in enumerate(r):
                if PALETTE[ch]:
                    d.rectangle((x + i * scale, y + j * scale, x + (i + 1) * scale - 1,
                                 y + (j + 1) * scale - 1), fill=PALETTE[ch])

    for n, (name, art) in enumerate(MOTIFS):
        x, y = n % cols * cell, n // cols * 128
        put(art, x + 10, y + 8, big)
        d.text((x + 10, y + 108), name, fill=(0, 0, 0))
    for g, colour in enumerate(grounds):
        y = lines * 128 + g * 44
        d.rectangle((0, y, im.width, y + 43), fill=colour)
        for n, (_, art) in enumerate(MOTIFS):
            put(art, 4 + n * 40, y + 6, 2)
    for n, (name, art) in enumerate(LARGE):
        put(art, 10 + n % 8 * 84, top + len(grounds) * 44 + 6 + n // 8 * 72, 2)
    im.save(path)


if __name__ == '__main__':
    preview(sys.argv[1])
