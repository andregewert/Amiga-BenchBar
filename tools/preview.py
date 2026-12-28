#!/usr/bin/env python3
# preview.py - pictures of BenchBar with its themes, for the README
#
# Copyright (c) 2026 André Gewert <agewert@ubergeek.de>, MIT License
#
#   preview.py <directory with ADF images of AmigaOS 3.2> <output directory>
#
# Compiles the drawing code of the bar for the host (tools/preview/) and lets it
# draw a small Workbench with bar and start menu for every theme. The menu has the
# desktop files of appdb/examples. Their icons and the font come from the disks
# GlowIcons3.2.adf, Workbench3.2.adf and Fonts.adf (drawer ADF of the CD); nothing of
# that is part of BenchBar. Without the icons the neutral window symbol is drawn.
# Needs Pillow and a C compiler; the build of BenchBar needs neither this nor the
# pictures.

import glob, os, struct, subprocess, sys, tempfile
from PIL import Image

import patterns

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FONT = ('helvetica', '13')
LARGE = ('Classic95', 880, 330)                 # picture on its own: theme, size
SHEETS = {                                       # overviews, two themes in a row
    'themes.png': ('Classic95', 'Workbench13', 'Walnut', 'Glass', 'Carbon', 'DockDark'),
    'themes-more.png': ('Midnight', 'Lagoon', 'Weave', 'Dock', 'Boing', 'Starlight', 'Aluminium', 'Denim'),
}
SMALL = (640, 280)
SOURCES = ['tools/preview/preview.c', 'src/draw.c', 'src/tint.c', 'src/layout.c', 'src/theme.c', 'src/motifs.c',
           'src/settings.c', 'src/badge.c', 'src/groups.c', 'src/startmenu.c', 'src/image.c', 'src/applets.c',
           'src/winlist.c', 'applets/sysmeter/meter.c', 'applets/clocks/faces.c', 'applets/netstatus/netpics.c',
           'applets/cliphistory/clippic.c', 'appdb/src/deskfile.c', 'appdb/src/desktop.c',
           'amiga-devkit/src/natsort.c']
INCLUDES = ['src', 'common', 'appdb/include', 'appdb/src', 'applets/sysmeter', 'applets/clocks', 'applets/netstatus',
            'applets/cliphistory', 'applets/screenshot', 'amiga-devkit/src', 'tools/preview']


class Disk:
    """ an ADF image, OFS or FFS """
    def __init__(self, path):
        self.data = open(path, 'rb').read()
        self.ffs = self.data[3] & 1

    def block(self, n):
        return self.data[n * 512:n * 512 + 512]

    def read(self, path):
        """ the content of a file, None if there is none """
        n = len(self.data) // 1024
        for part in path.split('/'):
            n = self.entry(self.block(n), part)
            if not n:
                return None
        head, out = self.block(n), b''
        size, ext = long(head, 324), head
        while True:
            for i in range(long(ext, 8)):
                b = self.block(long(ext, 308 - 4 * i))
                out += b if self.ffs else b[24:24 + long(b, 12)]
            if not long(ext, 504):
                return out[:size]
            ext = self.block(long(ext, 504))

    def entry(self, drawer, name):
        for i in range(72):
            n = long(drawer, 24 + 4 * i)
            while n:
                b = self.block(n)
                if b[433:433 + b[432]].decode('latin-1').lower() == name.lower():
                    return n
                n = long(b, 496)
        return 0


def long(block, at):
    return struct.unpack('>i', block[at:at + 4])[0]


def unpack(data, depth, count):
    """ the run length encoding of colour icons: values of depth bits after 8 bit controls """
    bits, at, out = int.from_bytes(data, 'big'), len(data) * 8, []

    def take(n):
        nonlocal at
        at -= n
        return bits >> at & ((1 << n) - 1)
    while len(out) < count and at >= 8:
        c = take(8)
        if c < 128:
            out += [take(depth) for _ in range(min(c + 1, at // depth))]
        elif c > 128:
            out += [take(depth)] * (257 - c)
    return out[:count]


def colour_icon(info):
    """ width, height and pixels (ARGB) of the first image in FORM ICON, or None """
    at = info.rfind(b'FORM') if info else -1
    if at < 0 or info[at + 8:at + 12] != b'ICON':
        return None
    at += 12
    while at + 8 <= len(info):
        kind, size = info[at:at + 4], long(info, at + 4)
        body = info[at + 8:at + 8 + size]
        if kind == b'FACE':
            w, h = body[0] + 1, body[1] + 1
        elif kind == b'IMAG':
            clear, colours, flags, packed, pal_packed, depth, n, pal = struct.unpack('>6B2H', body[:10])
            pixels, palette = body[10:11 + n], body[11 + n:12 + n + pal]
            pixels = unpack(pixels, depth, w * h) if packed else list(pixels)
            palette = unpack(palette, 8, 3 * (colours + 1)) if pal_packed else palette
            argb = [0xff000000 | palette[3 * i] << 16 | palette[3 * i + 1] << 8 | palette[3 * i + 2]
                    for i in range(colours + 1)]
            if flags & 1:
                argb[clear] = 0
            return w, h, [argb[p] for p in pixels]
        at += 8 + size + (size & 1)
    return None


def write_raw(path, w, h, pixels):
    with open(path, 'wb') as f:
        f.write(struct.pack('=II%dI' % len(pixels), w, h, *pixels))


def write_font(raw, path):
    """ a bitmap font (Hunk file with struct TextFont) as C tables """
    hunks = struct.unpack('>I', raw[8:12])[0]
    h = raw[28 + 4 * hunks:]
    at = 78
    height, _, _, xs, base, _, _, lo, hi = struct.unpack('>HBBHHHHBB', h[at:at + 14])
    data, mod, loc, space, kern = struct.unpack('>IHIII', h[at + 14:at + 32])
    out = ['#define FONT_LO %d' % lo, '#define FONT_HI %d' % hi, '#define FONT_H %d' % height,
           '#define FONT_BASE %d' % base,
           'typedef struct Glyph { int kern, space, width; unsigned bits[FONT_H]; } Glyph;',
           'static const Glyph glyph[] = {']
    for i in range(hi - lo + 2):
        off, w = struct.unpack('>HH', h[loc + 4 * i:loc + 4 * i + 4])
        s = struct.unpack('>h', h[space + 2 * i:space + 2 * i + 2])[0] if space else xs
        k = struct.unpack('>h', h[kern + 2 * i:kern + 2 * i + 2])[0] if kern else 0
        rows = [sum((h[data + y * mod + (off + x >> 3)] >> (7 - (off + x & 7)) & 1) << 31 - x for x in range(w))
                for y in range(height)]
        out.append('{ %d, %d, %d, { %s } },' % (k, s, w, ', '.join('0x%xU' % r for r in rows)))
    open(path, 'w').write('\n'.join(out + ['};', '']))


def write_strings(path):
    """ the texts of the catalog description as an array, their numbers as macros """
    out, macros, at = [], [], None
    for line in open(ROOT + '/catalogs/BenchBar.cd', encoding='latin-1'):
        if line.startswith('MSG_') and '(' in line:
            macros.append('#define %s %d' % (line.split()[0], len(out)))
            at = len(out)
            out.append('""')
        elif at is not None and line[0] != ';':
            out[at] = '"%s"' % line.rstrip('\n').replace('"', '\\"')
            at = None
    open(path, 'w', encoding='latin-1').write('\n'.join(macros) + '\nstatic const char *const builtin[] = {\n' +
                                              ',\n'.join(out) + '\n};\n')


def write_apps(disks, out):
    """ apps.txt and the icons, from the desktop files """
    lines = []
    for path in sorted(glob.glob(ROOT + '/appdb/examples/*.desktop'), key=str.lower):
        keys = dict(l.rstrip('\n').split('=', 1) for l in open(path, encoding='latin-1') if '=' in l and l[0] != '#')
        lines.append('%s\t%s\t%s\n' % (keys['Name'], keys['Categories'], keys.get('X-Amiga-QuickLaunchPosition', 0)))
        info = keys.get('Icon', keys['Exec'] + '.info').split(':', 1)[1]
        for disk in disks:
            icon = colour_icon(disk.read(info))
            if icon:
                write_raw('%s/%d.raw' % (out, len(lines) - 1), *icon)
                break
    open(out + '/apps.txt', 'w', encoding='latin-1').write(''.join(lines))


def main():
    adf, target = sys.argv[1:]
    disk = lambda name: Disk(os.path.join(adf, name + '.adf'))
    with tempfile.TemporaryDirectory() as tmp:
        font = disk('Fonts').read('/'.join(FONT))
        write_font(font, tmp + '/font.h')
        write_strings(tmp + '/messages.h')
        write_apps([disk('GlowIcons3.2'), disk('Workbench3.2')], tmp)
        for name, (rows, palette) in patterns.PATTERNS.items():
            rows = rows()
            write_raw('%s/%s.raw' % (tmp, name), len(rows[0]), len(rows),
                      [int(palette[p], 16) for row in rows for p in row])
        # amiga.h stands in for every system header
        for f in SOURCES + ['src/draw.h', 'src/tint.h', 'src/pattern.h', 'src/icons.h', 'common/locale.h']:
            for line in open(os.path.join(ROOT, f), encoding='latin-1'):
                if line.startswith('#include <') and '/' in line:
                    name = tmp + '/' + line.split('<')[1].split('>')[0]
                    os.makedirs(os.path.dirname(name), exist_ok=True)
                    open(name, 'w').write('#include "amiga.h"\n')
        subprocess.run(['cc', '-g', '-w', '-fsanitize=address,undefined', '-o', tmp + '/preview', '-I' + tmp] +
                       ['-I%s/%s' % (ROOT, i) for i in INCLUDES] + ['%s/%s' % (ROOT, s) for s in SOURCES], check=True)

        def draw(theme, w, h):
            path = '%s/themes/%s.theme' % (ROOT, theme)
            subprocess.run([tmp + '/preview', tmp, path, tmp + '/out.ppm', str(w), str(h), 'Theme: ' + theme],
                           check=True, env=dict(os.environ, ASAN_OPTIONS='detect_leaks=0'))
            return Image.open(tmp + '/out.ppm').copy()
        os.makedirs(target, exist_ok=True)
        draw(*LARGE).save(target + '/preview.png', optimize=True)
        gap, (w, h) = 12, SMALL
        for name, themes in SHEETS.items():
            sheet = Image.new('RGB', (2 * w + gap, len(themes) // 2 * (h + gap) - gap), (255, 255, 255))
            for i, theme in enumerate(themes):
                sheet.paste(draw(theme, w, h), (i % 2 * (w + gap), i // 2 * (h + gap)))
            sheet.save(os.path.join(target, name), optimize=True)


if __name__ == '__main__':
    main()
