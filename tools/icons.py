#!/usr/bin/env python3
# icons.py - Workbench icons of the BenchBar distribution
#
# Copyright (c) 2026 André Gewert <agewert@ubergeek.de>, MIT License
#
# The icon writer and the motifs drawer, readme, license, install and tiles
# come from amiga-devkit/tools/amigaicons.py (git submodule). This file adds
# the motifs of the programs:
#   benchbar  the start button
#   prefs     the start button with a cog wheel
#   appdb     a database (cylinder) with coloured programs on it
#   editor    the database with a pencil in front of it
#   netstatus two computers in a network
#   polar     a clock of two rings (PolarClock)
#   binary    a clock of dots (BinaryClock)
#   meter     three bars (SysMeter)
#   clip      a clipboard with a written sheet (ClipHistory)
#   notes     a yellow note with a folded corner (Notes)
#   camera    a camera (Screenshot)
#   bubble    a speech bubble (HeraldCenter)
# The NewIcons have motifs of their own, without a screen: a start button for
# benchbar, the same with a cog wheel for prefs, blue layers for appdb and
# editor, a globe with a network cable for netstatus. Those of the clocks,
# the bars, the clipboard and the note stand on the platform.
#
# Run directly (or "make icons") to write sample icons of all styles to
# icons/<Style>/ and a preview picture icons/preview.png.

import math, os, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'amiga-devkit', 'tools'))
import amigaicons as gi  # noqa: E402

from amigaicons import WBDRAWER, WBTOOL, WBPROJECT  # noqa: E402,F401

BLACK, WHITE = gi.BLACK, gi.WHITE
DESK = ((150, 190, 240), (60, 100, 170))        # background of the screen


# ------------------------------------------------------ classic pictures ---
# pens: 0 grey, 1 black, 2 white, 3 blue. Colour 0 that touches the edge of
# the picture is transparent, so every motif is closed by an outline.

def c_put(c):
    """ a function that sets a pixel, if it is in the picture """
    def put(x, y, pen):
        if 0 <= x < c.w and 0 <= y < c.h:
            c.p[y][x] = pen
    return put


def c_knob(c, cx, cy, r, symbol):
    """ the round start button in its ring, see knob() """
    put = c_put(c)
    for y in range(c.h):
        for x in range(c.w):
            d = math.hypot(x - cx, y - cy)
            if d <= r:
                put(x, y, 1 if d > r - 1.1 else 2 if d > r - 2.7 else 1 if d > r - 3.7 else 3)
    power(put, cx, cy, symbol, 2, 2)


def pic_benchbar():
    c = gi.Canvas(40, 24)
    c_knob(c, 19.5, 11.5, 12.05, 5)
    return c


COG = ('.....###.....',
       '.##..###..##.',
       '.###########.',
       '..#########..',
       '..###...###..',
       '####.....####',
       '####.....####',
       '####.....####',
       '..###...###..',
       '..#########..',
       '.###########.',
       '.##..###..##.',
       '.....###.....')


def pic_prefs():
    c = gi.Canvas(40, 24)
    c_knob(c, 14.5, 10.5, 11.05, 4.5)
    put, x0, y0 = c_put(c), 22, 10
    body = {(x0 + x, y0 + y) for y, row in enumerate(COG) for x, sign in enumerate(row) if sign == '#'}
    for x, y in body:
        for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            if (x + a, y + b) not in body:
                put(x + a, y + b, 1)
    for x, y in body:
        put(x, y, 2)
    c.rect(x0 + 5, y0 + 5, x0 + 7, y0 + 7, 3)   # the hole
    return c


def pic_appdb():
    c = gi.Canvas(40, 24)
    for x in range(7, 33):
        a = int(round(3 * max(0.0, 1 - ((x - 19.5) / 13.0) ** 2) ** 0.5))
        for y in range(3 - a, 20 + a + 1):
            line = x in (7, 32) or y in (3 - a, 3 + a, 9 + a, 14 + a, 20 + a)
            c.p[y][x] = 1 if line else 3 if x > 26 and y > 3 + a else 2
    return c


def pencil(put, x, y, body, edge, wood, n, half=2):
    """ a pencil with its tip at x, y, leaning to the upper right; n: its
        length, half: half its width in pixels """
    for py in range(y - n - half, y + 1):
        for px in range(x, x + n + half + 1):
            along, across = (px - x) + (y - py), (px - x) - (y - py)
            width = min(2 * half, along)        # pointed at the tip
            if along > 2 * n or abs(across) > width:
                continue
            put(px, py, edge if abs(across) >= width - 1 or along >= 2 * n - 1 or along < 3
                else wood if along < 4 * half else body)


def pic_editor():
    c = pic_appdb()

    def put(x, y, col):
        if 0 <= x < 40 and 0 <= y < 24:
            c.p[y][x] = col
    pencil(put, 19, 22, 3, 1, 2, 15)
    return c


def pic_netstatus():
    c = gi.Canvas(40, 24)
    for x, y in ((16, 0), (2, 6)):              # the rear one first
        c.rect(x, y, x + 21, y + 12, 2)
        c.frame(x, y, x + 21, y + 12, 1, 1)
        c.rect(x + 3, y + 2, x + 18, y + 10, 3)
        c.frame(x + 3, y + 2, x + 18, y + 10, 1, 1)
    c.rect(10, 19, 15, 20, 1)
    c.rect(6, 21, 19, 22, 1)
    c.rect(20, 21, 31, 21, 1)                   # the cable
    c.rect(31, 13, 31, 21, 1)
    return c


# ---------------------------------------------------------- Modern Icons ---

KNOB, KNOB_EDGE = ((130, 232, 100), (20, 128, 38)), (12, 72, 26)   # the start button


def power(put, cx, cy, r, w, colour):
    """ the power symbol: a ring with the radius r, open at the top, and a
        stroke in it, w: how thick they are                               """
    reach = int(r + w + 2)
    for y in range(int(cy) - reach, int(cy) + reach + 1):
        for x in range(int(cx) - reach, int(cx) + reach + 1):
            dx, dy = x - cx, y - cy
            ring = abs(math.hypot(dx, dy) - r) <= w / 2 and abs(math.degrees(math.atan2(dx, -dy))) > 33
            if ring or (abs(dx) <= w / 2 and -r - w / 2 - 0.5 <= dy <= 0):
                put(x, y, colour)


def knob(s, c, cx, cy, r, symbol):
    """ the round start button in a metal ring; symbol: radius of its power symbol """
    box = int(cx - r) + 1, int(cy - r) + 1, int(cx + r), int(cy + r)
    face, metal = s.ramp(*KNOB)(*box), s.ramp((250, 250, 252), (120, 122, 136))(*box)
    for y in range(box[1] - 1, box[3] + 2):
        for x in range(box[0] - 1, box[2] + 2):
            d = math.hypot(x - cx, y - cy)
            if d <= r:
                c.put(x, y, s.line((70, 72, 84)) if d > r - 1.1 else metal(x, y) if d > r - 3.6
                      else s.line(KNOB_EDGE) if d > r - 4.6 else face(x, y))
    power(lambda x, y, col: c.put(x + 1, y + 1, col), cx, cy, symbol, 3, KNOB_EDGE)
    power(c.put, cx, cy, symbol, 3, WHITE)


def m_benchbar(s, c):
    knob(s, c, 20.5, 18.5, 18.05, 7.5)


def wheel(s, c, cx, cy, r, colours, edge):
    """ a cog wheel with eight teeth, seen from the front """
    def solid(x, y):
        d, turn = math.hypot(x - cx, y - cy), math.atan2(y - cy, x - cx)
        if d <= r * 0.74:
            return d >= r * 0.33
        turn -= round(turn / (math.pi / 4)) * math.pi / 4       # from the middle of the next tooth
        return d * math.cos(turn) <= r + 0.1 and abs(d * math.sin(turn)) <= 2.1
    box = int(cx - r), int(cy - r), int(cx + r), int(cy + r)
    body = {(x, y) for x in range(box[0] - 2, box[2] + 3) for y in range(box[1] - 2, box[3] + 3) if solid(x, y)}
    for x, y in body:
        for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            if (x + a, y + b) not in body:
                c.put(x + a, y + b, edge)
    shade = s.ramp(*colours)(*box)
    for x, y in body:                           # light on the upper edges
        c.put(x, y, WHITE if (x, y - 1) not in body and y < cy else shade(x, y))


def m_prefs(s, c):
    knob(s, c, 16.5, 16.5, 16.05, 6.5)
    wheel(s, c, 29.5, 26.5, 9.6, ((255, 224, 120), (226, 146, 36)), (92, 56, 10))


def m_appdb(s, c):
    x0, x1, rx, ry, top, bottom = 5, 36, 16.0, 5.0, 7, 30
    tones = [gi.mix(gi.GREY[0], WHITE, 0.6), gi.GREY[0], gi.mix(*gi.GREY, 0.5), gi.GREY[1],
             gi.dim(gi.GREY[1], 0.8)]
    edge = s.line(gi.GREY[1])

    def arc(x):
        return ry * max(0.0, 1 - ((x - 20.5) / rx) ** 2) ** 0.5
    for x in range(x0, x1 + 1):
        a = int(round(arc(x)))
        for y in range(top - a, bottom + a + 1):
            if y <= top + a:                                    # the lid
                p = gi.mix(gi.GREY[0], WHITE, 0.8)
            else:
                p = tones[min(4, (x - x0) * 5 // (x1 - x0 + 1))]
            if x in (x0, x1) or y in (top - a, bottom + a) or y == top + a:
                p = edge
            elif y in (15 + a, 23 + a):                         # the grooves
                p = gi.dim(gi.GREY[1], 0.7)
            c.put(x, y, p)
    # the programs
    for x, y, col in ((9, 14, gi.RED), (17, 16, gi.GREEN), (25, 14, gi.BLUE)):
        c.rect(x, y, x + 6, y + 6, s.line(col[1]))
        c.rect(x + 1, y + 1, x + 5, y + 5, s.ramp(*col)(x, y, x + 6, y + 6))


def m_editor(s, c):
    m_appdb(s, c)
    pencil(c.put, 20, 34, (250, 200, 60),
           BLACK, (240, 215, 170), 18)


def m_netstatus(s, c):
    c.rect(20, 32, 33, 33, s.line(gi.GREY[1]))  # the cable
    c.rect(32, 20, 33, 33, s.line(gi.GREY[1]))
    for x, y in ((16, 2), (2, 10)):
        c.rect(x, y, x + 23, y + 17, s.line(gi.GREY[1]))
        c.rect(x + 1, y + 1, x + 22, y + 16, s.ramp(*gi.GREY)(x + 1, y + 1, x + 22, y + 16))
        c.rect(x + 3, y + 3, x + 20, y + 14, s.line(gi.BLUE[1]))
        c.rect(x + 4, y + 4, x + 19, y + 13, s.ramp(*DESK)(x + 4, y + 4, x + 19, y + 13))
    c.rect(11, 28, 16, 30, s.line(gi.GREY[1]))
    c.rect(7, 31, 20, 34, s.line(gi.GREY[1]))
    c.rect(8, 32, 19, 33, s.ramp(*gi.GREY)(8, 32, 19, 33))


def rings(put, cx, cy, r, colours, minute):
    """ the face of PolarClock with the radius r at ten hours and the given
        minutes; colours: outline, ground, off, minutes, hours           """
    outline, ground, off, minutes, hours = colours
    for y in range(int(cy - r), int(cy + r) + 2):
        for x in range(int(cx - r), int(cx + r) + 2):
            d = math.hypot(x - cx, y - cy) / r
            turn = math.atan2(x - cx, cy - y) / 2 / math.pi % 1
            if d > 1:
                continue
            col = outline if d > 1 - 1.1 / r else ground
            if 0.60 < d <= 0.89:
                col = minutes if turn < minute / 60 else off
            elif 0.17 < d <= 0.48:
                col = hours if turn < (10 + minute / 60) / 12 else off
            put(x, y, col(x, y) if callable(col) else col)


def dots(time):
    """ the dots of BinaryClock for four digits: column, row from the top, on """
    for column, (digit, count) in enumerate(zip(time, (2, 4, 3, 4))):
        for bit in range(count):
            yield column, 3 - bit, digit >> bit & 1


def pic_polar():
    c = gi.Canvas(40, 24)
    def put(x, y, col):
        if 0 <= x < 40 and 0 <= y < 24:
            c.p[y][x] = col
    rings(put, 19.5, 11.5, 11.9, (1, 2, 2, 3, 1), 22)
    return c


def pic_binary():
    c = gi.Canvas(40, 24)
    c.rect(7, 0, 32, 23, 1)
    for column, row, on in dots((1, 7, 4, 7)):
        x, y = 9 + 6 * column, 1 + 6 * row - (row > 0)
        c.rect(x, y + 1, x + 3, y + 3, (2 if column < 2 else 3) if on else 1)
        if not on:
            c.rect(x + 1, y + 2, x + 2, y + 2, 3 if column < 2 else 2)
    return c


BARS = (45, 80, 25)                             # percent


def pic_meter():
    c = gi.Canvas(40, 24)
    c.rect(7, 0, 32, 23, 1)
    for i, percent in enumerate(BARS):
        x, full = 9 + 8 * i, round(20 * percent / 100)
        c.rect(x, 2, x + 5, 21, 0)
        c.rect(x, 22 - full, x + 5, 21, (2, 3, 2)[i])
    return c


def m_meter(s, c):
    c.rect(3, 4, 36, 35, s.line((40, 40, 50)))
    c.rect(4, 5, 35, 34, s.ramp(*CLOCK_GROUND)(4, 5, 35, 34))
    tones = (((130, 225, 130), (30, 140, 50)), ((120, 170, 250), (40, 80, 200)), ((255, 220, 110), (225, 150, 30)))
    for i, percent in enumerate(BARS):
        x, full = 6 + 10 * i, round(26 * percent / 100)
        c.rect(x, 7, x + 7, 32, CLOCK_OFF)
        c.rect(x, 33 - full, x + 7, 32, s.ramp(*tones[i])(x, 7, x + 7, 32))


def pic_clip():
    c = gi.Canvas(40, 24)
    c.rect(8, 2, 31, 23, 1)
    c.rect(10, 3, 29, 22, 3)
    c.rect(12, 5, 27, 21, 2)
    c.rect(14, 1, 25, 5, 1)
    c.rect(16, 2, 23, 4, 0)
    c.rect(18, 0, 21, 1, 1)
    for y, x in ((8, 25), (11, 23), (14, 20), (17, 24)):
        c.rect(14, y, x, y, 1)
    return c


def m_clip(s, c):
    edge = (84, 48, 16)
    c.poly([(7, 5), (32, 5), (32, 38), (7, 38)], s.ramp((222, 160, 90), (150, 92, 40))(7, 5, 32, 38), s.line(edge))
    c.rect(10, 9, 29, 35, s.ramp(*gi.PAPER)(10, 9, 29, 35))
    for i, y in enumerate(range(15, 33, 4)):
        c.rect(13, y, (26, 24, 20, 25, 18)[i], y + 1, gi.BLUE[1] if i == 0 else gi.TEXT)
    c.disc(20, 4, 3, s.ramp(*gi.GREY)(16, 1, 23, 8), s.line(gi.GREY[1]))
    c.rect(13, 4, 26, 10, s.line((60, 62, 74)))
    c.rect(14, 5, 25, 9, s.ramp(*gi.GREY)(14, 5, 25, 9))


def pic_notes():
    c = gi.Canvas(40, 24)
    for y in range(1, 23):                      # the lower right corner is folded
        right = min(31, 46 - y)
        c.rect(8, y, right, y, 1)
        if 1 < y < 22:
            c.rect(9, y, right - 1, y, 3 if y < 5 else 2)
        if y > 15:
            c.rect(24, y, right - 1, y, 3)
            c.rect(24, y, 24, y, 1)
    c.rect(24, 15, 31, 15, 1)
    for y, x in ((7, 27), (10, 24), (13, 27), (16, 20), (19, 18)):
        c.rect(12, y, x, y, 1)
    return c


def m_notes(s, c):
    line = s.line((150, 104, 16))
    c.poly([(5, 5), (35, 5), (35, 26), (26, 35), (5, 35)], s.ramp((255, 238, 130), (250, 206, 60))(5, 5, 35, 35), line)
    c.rect(6, 6, 34, 9, s.ramp((248, 198, 70), (232, 166, 40))(6, 6, 34, 9))
    c.poly([(26, 26), (35, 26), (26, 35)], (255, 247, 200), line)
    for i, y in enumerate(range(13, 31, 4)):
        c.rect(9, y, (30, 26, 30, 21, 18)[i], y + 1, gi.TEXT)


CLOCK_OFF, CLOCK_GROUND = (84, 86, 100), ((62, 64, 76), (30, 31, 40))


def m_polar(s, c):
    rings(c.put, 19.5, 19.5, 17.5,
          (s.line((40, 40, 50)), s.ramp(*CLOCK_GROUND)(2, 2, 37, 37), CLOCK_OFF,
           s.ramp((120, 170, 250), (40, 80, 200))(2, 2, 37, 37),
           s.ramp((255, 220, 110), (225, 150, 30))(11, 11, 28, 28)), 22)


def m_binary(s, c):
    c.rect(3, 4, 36, 35, s.line((40, 40, 50)))
    c.rect(4, 5, 35, 34, s.ramp(*CLOCK_GROUND)(4, 5, 35, 34))
    for column, row, on in dots((1, 7, 4, 7)):
        x, y = 6 + 7 * column + column // 2, 7 + 7 * row
        light, dark = ((255, 220, 110), (225, 150, 30)) if column < 2 else ((130, 225, 130), (30, 140, 50))
        c.rect(x, y, x + 4, y + 4, s.ramp(light, dark)(x, y, x + 4, y + 4) if on else CLOCK_OFF)


# -------------------------------------------------------------- NewIcons ---

# colours that are not in the palette of the package
N_SKY = (170, 204, 238)                         # light blue
N_DGREEN = (17, 85, 34)


# Free-standing objects on the green platform. The programs that belong
# together share an object: BenchBar and its preferences the start button,
# AppDb and its editor the blue layers.

# the power symbol as an ellipse, a circle that lies in a top face
POWER = ('........##........',
         '....#...##...#....',
         '..###...##...###..',
         '.###....##....###.',
         '.###....##....###.',
         '.###..........###.',
         '..###........###..',
         '...############...',
         '.....########.....')


def start_button(c, x0, y0, a, h):
    """ a big push button with a green power symbol, its left corner on
        the ground at (x0, y0), h: how far it stands out                  """
    ground = gi.Box(x0, y0, a, a, 0)
    gi.platform(c, x0 - 4, y0 + 1, a + 3, a + 2, ground)
    box = gi.Box(x0, y0 - h, a, a, h)
    box.draw(c, gi.N_G204, gi.N_G102, gi.N_G170, edge=WHITE)
    for u in range(1, 2 * a + 1):               # light on the upper left edges
        c.put(box.x0 + u, box.ytop(u) + 1, WHITE)
    left, top = box.x0 + a, box.y0 - 5
    for y, row in enumerate(POWER):
        for x, sign in enumerate(row):
            if sign == '#':
                c.put(left + x, top + y, gi.N_GREEN)
                if y + 1 == len(POWER) or POWER[y + 1][x] != '#':
                    c.put(left + x, top + y + 1, N_DGREEN)


def n_benchbar(c, sel):
    """ the start button; selected: it is pressed """
    start_button(c, 4, 29, 8, 4 if sel else 10)


def cog(c, cx, cy, r, turned):
    """ a cog wheel seen from the front, with its thickness on the left;
        turned: by half a tooth                                          """
    def solid(x, y):
        d = math.hypot(x, y)
        if d < r * 0.36:
            return False
        t = math.degrees(math.atan2(y, x)) + (22.5 if turned else 0)
        return d <= (r + 0.3 if abs((t + 22.5) % 45 - 22.5) < 12 else r * 0.74)
    R = range(-r - 3, r + 4)
    front = {(x, y) for x in R for y in R if solid(x, y)}
    side = {(x - d, y) for x, y in front for d in (1, 2)} - front
    body = front | side
    for x, y in body:
        for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            if (x + a, y + b) not in body:
                c.put(cx + x + a, cy + y + b, BLACK)
    for x, y in side:
        c.put(cx + x, cy + y, gi.N_G51)
    for x, y in front:
        light = (x - 1, y) not in front or (x, y - 1) not in front
        c.put(cx + x, cy + y, WHITE if light else gi.N_YELLOW)


def n_prefs(c, sel):
    """ the start button with a cog wheel; selected: the wheel has turned """
    start_button(c, 4, 25, 8, 10)
    cog(c, 30, 30, 9, sel)


def n_appdb(c, sel):
    """ three layers with a program on each; selected: the top one lifts """
    base = gi.Box(9, 24, 8, 5, 5)
    gi.platform(c, 7, 33, 12, 5, base)
    for i, col in enumerate((gi.N_YELLOW, gi.N_GREEN, gi.N_RED)):
        box = gi.Box(9, 24 - 7 * i - (2 if sel and i == 2 else 0), 8, 5, 5)
        box.draw(c, N_SKY, gi.N_BLUE, gi.N_LBLUE, edge=WHITE)
        for t in (2, 3, 4):
            box.face_line(c, t, 14, 19, col)


def n_editor(c, sel):
    """ selected: the pencil has moved """
    n_appdb(c, False)
    d = 2 if sel else 0
    pencil(c.put, 19 + d, 32 - d, gi.N_YELLOW, gi.N_G51, WHITE, 14)


# a rough map of the world: 10 degrees per character, from 180 W, 80 N on
WORLD = ('....####..#####.....................',
         '..#########.###.......##.##########.',
         '.###########.#....#..###############',
         '.....#######.....####.############.#',
         '.....######......##################.',
         '......####.......##.#.##########.#..',
         '......###.......#######.########....',
         '.......##.......########.#.##.#.....',
         '.........##......########..#..#.....',
         '..........####....######....#.##....',
         '.........######.....###......#.##...',
         '.........######.....###.........#...',
         '..........####......###.#.....####..',
         '..........###.......##.......#####..',
         '..........##.........#.......#..##..',
         '..........#.........................')


def n_netstatus(c, sel):
    """ a globe with a network cable; selected: the globe has turned """
    cx, cy, r = 18, 15, 14
    p = gi.Rhombus(3, 34, 12, 5)
    p.draw(c, gi.N_GREEN)
    for x in range(12, 27):                     # shadow of the globe
        for y in range(28, 34):
            if ((x - 19) / 7) ** 2 + ((y - 31) / 2.5) ** 2 <= 1 and c.p[y][x] == gi.N_GREEN:
                c.put(x, y, gi.N_G51)
    cable = [(x, 14) for x in range(30, 35)] + [(35, 15), (36, 16)] + \
            [(37, y) for y in range(17, 28)] + [(36, 28), (35, 29), (34, 30)]
    for colour, d in ((BLACK, 1), (gi.N_YELLOW, 0)):
        for x, y in cable:
            c.rect(x - d, y - d, x + 1 + d, y + 1 + d, colour)
    c.disc(cx, cy, r, gi.N_BLUE, BLACK)
    for y in range(-r, r + 1):
        for x in range(-r, r + 1):
            if c.p[cy + y][cx + x] != gi.N_BLUE:
                continue
            lat = math.asin(y / (r + 0.5))
            lon = math.degrees(math.asin(max(-1, min(1, x / ((r + 0.5) * math.cos(lat))))))
            row = int((math.degrees(lat) + 80) // 10)
            col = int((lon + (-60 if sel else 10) + 180) // 10) % 36
            land = 0 <= row < len(WORLD) and WORLD[row][col] == '#'
            bright = (x + 7) ** 2 + (y + 6) ** 2 < 14
            if land:
                c.put(cx + x, cy + y, gi.N_GREEN)
            elif abs(math.degrees(lat)) > 72:
                c.put(cx + x, cy + y, WHITE)
            elif bright:
                c.put(cx + x, cy + y, gi.N_LBLUE)
    plug = gi.Box(20, 34, 6, 3, 4)
    plug.draw(c, WHITE, gi.N_G102, gi.N_G204, edge=WHITE)
    for i in range(3):                          # its contacts
        for k in range(5):
            c.put(plug.x0 + 3 + 2 * i + k, plug.y0 + i - k // 2, gi.N_YELLOW)


def n_polar(c, sel):
    """ a standing disc; selected: later """
    gi.Rhombus(3, 34, 12, 5).draw(c, gi.N_GREEN)
    for x in range(12, 28):                     # its shadow
        for y in range(28, 35):
            if ((x - 20) / 8) ** 2 + ((y - 31.5) / 2.5) ** 2 <= 1 and c.p[y][x] == gi.N_GREEN:
                c.put(x, y, gi.N_G51)
    for d in (2, 1):                            # its thickness, on the left
        c.disc(19 - d, 16, 15, gi.N_G51, BLACK)
    rings(c.put, 19.5, 16, 15.4, (BLACK, WHITE, gi.N_G204, gi.N_BLUE, gi.N_YELLOW), 40 if sel else 22)


def n_binary(c, sel):
    """ a box with the dots on its front; selected: a minute later """
    box = gi.Box(6, 14, 12, 3, 18)
    gi.platform(c, 1, 34, 14, 6, gi.Box(6, 32, 12, 3, 0))
    box.draw(c, WHITE, gi.N_G51, gi.N_G102, edge=gi.N_G204)
    for column, row, on in dots((1, 7, 4, 8 if sel else 7)):
        u, t = 9 + 5 * column, 3 + 4 * row
        for k in range(3):
            box.face_line(c, t + k, u, u + 3,
                          (gi.N_YELLOW if column < 2 else gi.N_GREEN) if on else gi.N_G51)


def n_meter(c, sel):
    """ the box of the binary clock with three bars; selected: other values """
    box = gi.Box(6, 14, 12, 3, 18)
    gi.platform(c, 1, 34, 14, 6, gi.Box(6, 32, 12, 3, 0))
    box.draw(c, WHITE, gi.N_G51, gi.N_G102, edge=gi.N_G204)
    for i, percent in enumerate((70, 60, 45) if sel else BARS):
        for t in range(3, 18):
            on = t >= 18 - round(15 * percent / 100)
            box.face_line(c, t, 9 + 7 * i, 13 + 7 * i, (gi.N_GREEN, gi.N_LBLUE, gi.N_YELLOW)[i] if on else gi.N_G51)


def n_clip(c, sel):
    """ a standing board with a sheet and a clamp; selected: another text """
    box = gi.Box(8, 13, 10, 2, 22)
    gi.platform(c, 3, 34, 13, 5, box)
    box.draw(c, WHITE, gi.N_G102, gi.N_TAN, edge=gi.N_TAN)
    for t in range(4, 20):
        box.face_line(c, t, 7, 20, WHITE)
    for i, t in enumerate(range(8, 19, 3)):
        box.face_line(c, t, 9, ((16, 18, 13, 17) if sel else (18, 15, 17, 12))[i], gi.N_BLUE if i == 0 else gi.N_G136)
    for t in range(1, 6):
        box.face_line(c, t, 9, 18, BLACK if t in (1, 5) else gi.N_G204 if t == 2 else gi.N_G136)
        for u in (9, 18):
            box.face_line(c, t, u, u, BLACK)


def n_notes(c, sel):
    """ a block of yellow notes, standing; selected: another text """
    box = gi.Box(8, 13, 10, 3, 20)
    gi.platform(c, 3, 33, 13, 6, box)
    box.draw(c, WHITE, gi.N_G204, gi.N_YELLOW, edge=WHITE)
    for u in range(1, 2 * box.b, 2):            # the edges of the sheets
        for t in range(2, box.h):
            c.put(box.x0 + u, box.ymid(u) + t, gi.N_G136)
    for t in (2, 3):
        box.face_line(c, t, 8, box.w - 2, gi.N_TAN)
    for i, t in enumerate(range(6, 18, 3)):
        box.face_line(c, t, 10, ((20, 16, 22, 14) if sel else (22, 18, 20, 15))[i], gi.N_G51)


def pic_camera():
    c = gi.Canvas(40, 24)
    c.rect(13, 1, 24, 5, 1)
    c.rect(14, 2, 23, 5, 2)
    c.rect(4, 5, 35, 22, 1)
    c.rect(5, 6, 34, 21, 3)
    c.rect(5, 6, 34, 7, 2)
    c.rect(29, 9, 32, 10, 2)
    for y in range(6, 22):                      # the lens; pixels are higher than wide
        for r, colour in ((8.0, 1), (7.0, 2), (5.0, 1)):
            half = int(1.35 * max(0, r * r - (y - 13.5) ** 2) ** 0.5)
            if half:
                c.rect(19 - half, y, 18 + half, y, colour)
    c.rect(15, 11, 17, 12, 2)
    return c


def m_camera(s, c):
    line = s.line((50, 54, 70))
    c.poly([(12, 11), (14, 6), (25, 6), (27, 11)], s.ramp((190, 196, 212), (130, 138, 160))(12, 6, 27, 11), line)
    c.poly([(4, 10), (35, 10), (37, 12), (37, 32), (35, 34), (4, 34), (2, 32), (2, 12)],
           s.ramp((176, 184, 204), (92, 100, 124))(2, 10, 37, 34), line)
    c.rect(4, 11, 35, 11, (216, 222, 234))
    c.disc(20, 22, 9, s.ramp((255, 255, 255), (170, 176, 190))(10, 13, 29, 32), line)
    c.disc(20, 22, 6, s.ramp((110, 170, 250), (20, 50, 130))(13, 16, 26, 29), line)
    c.disc(18, 20, 1, (225, 240, 255))
    c.rect(31, 14, 34, 16, s.ramp((255, 220, 110), (225, 150, 30))(31, 14, 34, 16))


def n_camera(c, sel):
    """ a camera, standing; selected: the lamp is on """
    box = gi.Box(5, 17, 12, 4, 15)
    gi.platform(c, 1, 34, 14, 6, gi.Box(5, 32, 12, 4, 0))
    box.draw(c, gi.N_G204, gi.N_G102, gi.N_G136, edge=WHITE)
    gi.Box(15, 13, 4, 2, 4).draw(c, gi.N_G204, gi.N_G102, gi.N_G136, edge=WHITE)     # the finder
    middle = 19                                 # the lens, sheared like the face
    for t in range(1, 14):
        for r, colour in ((6.5, BLACK), (5.5, gi.N_G204), (4.0, gi.N_BLUE)):
            half = int((max(0, r * r - (t - 7) ** 2)) ** 0.5)
            if half:
                box.face_line(c, t, middle - half, middle + half, colour)
    for t in (4, 5):
        box.face_line(c, t, 17, 18, N_SKY)
    for t in (2, 3):
        box.face_line(c, t, 28, 30, gi.N_YELLOW if sel else gi.N_G51)


def pic_bubble():
    c = gi.Canvas(40, 24)
    for y in range(1, 18):                      # the corners are round, pixels are higher than wide
        cut = (6, 3, 1)[min(y - 1, 17 - y)] if min(y - 1, 17 - y) < 3 else 0
        c.rect(4 + cut, y, 35 - cut, y, 1)
        if 1 < y < 17:
            edge = 2 + max(0, (6, 3, 1, 0)[min(min(y - 1, 17 - y), 3)] - 1)
            c.rect(4 + edge, y, 35 - edge, y, 2)
    for i in range(5):                          # the tail
        c.rect(10, 17 + i, 20 - 2 * i, 17 + i, 1)
        if i < 4:
            c.rect(12, 17 + i, 18 - 2 * i, 17 + i, 2)
    for x in (11, 18, 25):
        c.rect(x, 8, x + 3, 10, 3)
    return c


def balloon(x0, y0, x1, y1, r, tail):
    """ outline of a speech bubble: corners of the radius r, a tail at the lower left """
    pts = [(x0 + r, y0), (x1 - r, y0), (x1 - r // 3, y0 + r // 3), (x1, y0 + r), (x1, y1 - r),
           (x1 - r // 3, y1 - r // 3), (x1 - r, y1), (x0 + r + tail, y1), (x0 + r, y1 + tail), (x0 + r, y1),
           (x0 + r // 3, y1 - r // 3), (x0, y1 - r), (x0, y0 + r), (x0 + r // 3, y0 + r // 3)]
    return pts


def m_bubble(s, c):
    c.poly(balloon(2, 5, 37, 28, 7, 8), s.ramp((255, 160, 100), (214, 66, 20))(2, 5, 37, 34), s.line((130, 36, 8)))
    c.rect(9, 6, 30, 6, (255, 206, 170))
    for x in (11, 19, 27):
        c.disc(x, 17, 2, WHITE)


def n_bubble(c, sel):
    """ a thick speech bubble that stands on its tail; selected: other dots """
    def inside(u, t):                           # on the face: u to the right, t down
        if t > 17:
            return t < 25 and 5 <= u <= 5 + (25 - t)
        du, dt = max(5 - u, u - 22, 0), max(5 - t, t - 12, 0)
        return 0 <= u <= 27 and t >= 0 and du * du + dt * dt <= 29

    gi.platform(c, 3, 33, 13, 6, gi.Box(9, 33, 6, 3, 0))
    faces = [{(12 - d + u, 15 - (d + 1) // 2 - u // 2 + t) for u in range(28) for t in range(25) if inside(u, t)}
             for d in range(6)]                 # the first one is in front
    for shape, colour in ((set().union(*faces), WHITE), (faces[0], gi.N_YELLOW)):
        for x, y in shape:
            c.put(x, y, colour if {(x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)} <= shape else BLACK)
    for i, u in enumerate((6, 13, 20)):
        for k in range(4):
            for t in range(7, 11):
                c.put(12 + u + k, 15 - (u + k) // 2 + t, WHITE if sel and i == 1 else gi.N_BLUE)


gi.register('benchbar', pic_benchbar, m_benchbar, n_benchbar)
gi.register('prefs', pic_prefs, m_prefs, n_prefs)
gi.register('appdb', pic_appdb, m_appdb, n_appdb)
gi.register('editor', pic_editor, m_editor, n_editor)
gi.register('netstatus', pic_netstatus, m_netstatus, n_netstatus)
gi.register('polar', pic_polar, m_polar, n_polar)
gi.register('binary', pic_binary, m_binary, n_binary)
gi.register('meter', pic_meter, m_meter, n_meter)
gi.register('clip', pic_clip, m_clip, n_clip)
gi.register('notes', pic_notes, m_notes, n_notes)
gi.register('camera', pic_camera, m_camera, n_camera)
gi.register('bubble', pic_bubble, m_bubble, n_bubble)

ROLES = ('drawer', 'benchbar', 'prefs', 'appdb', 'editor', 'netstatus', 'polar', 'binary', 'meter', 'clip', 'notes', 'camera', 'bubble', 'readme', 'license', 'install')
SAMPLES = (('Drawer', 'drawer', WBDRAWER, {}),
           ('BenchBar', 'benchbar', WBTOOL, {}),
           ('BenchBarPrefs', 'prefs', WBTOOL, {}),
           ('AppDb', 'appdb', WBTOOL, {}),
           ('AppDbEditor', 'editor', WBTOOL, {}),
           ('NetStatus', 'netstatus', WBTOOL, {}),
           ('PolarClock', 'polar', WBTOOL, {}),
           ('BinaryClock', 'binary', WBTOOL, {}),
           ('SysMeter', 'meter', WBTOOL, {}),
           ('ClipHistory', 'clip', WBTOOL, {}),
           ('Notes', 'notes', WBTOOL, {}),
           ('Screenshot', 'camera', WBTOOL, {}),
           ('HeraldCenter', 'bubble', WBTOOL, {}))

if __name__ == '__main__':
    gi.write_samples(os.path.join(ROOT, 'icons'), SAMPLES, ROLES)
