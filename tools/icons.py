#!/usr/bin/env python3
# icons.py - Workbench icons of the BenchBar distribution
#
# Copyright (c) 2026 André Gewert <agewert@ubergeek.de>, MIT License
#
# The icon writer and the motifs drawer, readme, license, install and tiles
# come from amiga-devkit/tools/amigaicons.py (git submodule). This file adds
# the motifs of the programs:
#   benchbar  a screen with a window and the bar at its lower edge
#   prefs     sliders above the bar
#   appdb     a database (cylinder) with coloured programs on it
#   editor    the database with a pencil in front of it
#   netstatus two computers in a network
#
# Run directly (or "make icons") to write sample icons of all styles to
# icons/<Style>/ and a preview picture icons/preview.png.

import os, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'amiga-devkit', 'tools'))
import amigaicons as gi  # noqa: E402

from amigaicons import WBDRAWER, WBTOOL, WBPROJECT  # noqa: E402,F401

BLACK, WHITE = gi.BLACK, gi.WHITE
DESK = ((150, 190, 240), (60, 100, 170))        # background of the screen


# ------------------------------------------------------ classic pictures ---
# pens: 0 grey, 1 black, 2 white, 3 blue. Colour 0 that touches the edge of
# the picture is transparent, so every motif is closed by an outline.

def c_bar(c, x0, x1, y):
    """ the bar, 7 rows from y on: start button and two window buttons """
    c.rect(x0, y, x1, y, 1)
    c.rect(x0, y + 1, x1, y + 6, 0)
    c.rect(x0, y + 1, x1, y + 1, 2)
    c.rect(x0 + 1, y + 3, x0 + 7, y + 5, 1)
    c.rect(x0 + 10, y + 3, x0 + 19, y + 5, 3)
    c.rect(x0 + 22, y + 3, x1 - 2, y + 5, 2)


def pic_benchbar():
    c = gi.Canvas(40, 24)
    c.rect(1, 0, 38, 23, 3)
    c.frame(1, 0, 38, 23, 1, 1)
    c.rect(8, 3, 29, 12, 2)                     # a window
    c.frame(8, 3, 29, 12, 1, 1)
    c.rect(9, 5, 28, 5, 1)
    c_bar(c, 2, 37, 16)
    return c


def pic_prefs():
    c = gi.Canvas(40, 24)
    c.rect(1, 0, 38, 23, 2)
    c.frame(1, 0, 38, 23, 1, 1)
    for y, x in ((4, 24), (8, 10), (12, 17)):   # sliders
        c.rect(5, y, 34, y, 1)
        c.rect(x, y - 1, x + 3, y + 1, 3)
        c.frame(x, y - 1, x + 3, y + 1, 1, 1)
    c_bar(c, 2, 37, 16)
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


# ------------------------------------------------------------- GlowIcons ---

def bar(s, c, x0, x1, y):
    """ the bar, 9 rows from y on """
    c.rect(x0, y, x1, y + 8, s.ramp(*gi.GREY)(x0, y, x1, y + 8))
    c.line(x0, y, x1, y, WHITE)
    for a, b, col in ((x0 + 1, x0 + 9, gi.GREEN), (x0 + 12, x0 + 22, gi.BLUE),
                      (x0 + 25, x1 - 2, gi.PAPER)):
        c.rect(a, y + 2, b, y + 7, s.line(col[1]))
        c.rect(a + 1, y + 3, b - 1, y + 6, s.ramp(*col)(a, y + 2, b, y + 7))


def screen(s, c, colours):
    """ a screen with the bar at its lower edge """
    c.rect(1, 2, 40, 35, s.line(gi.GREY[1]))
    c.rect(2, 3, 39, 34, s.ramp(*colours)(2, 3, 39, 34))
    bar(s, c, 2, 39, 26)


def m_benchbar(s, c):
    screen(s, c, DESK)
    c.rect(8, 6, 32, 21, s.line(gi.GREY[1]))    # a window
    c.rect(9, 7, 31, 9, s.ramp(*gi.BLUE)(9, 7, 31, 9))
    c.rect(9, 10, 31, 20, s.ramp(*gi.PAPER)(9, 10, 31, 20))
    for y, x1 in ((12, 27), (15, 23), (18, 26)):
        c.line(12, y, x1, y, gi.TEXT)


def m_prefs(s, c):
    screen(s, c, gi.PAPER)
    for y, x, col in ((8, 26, gi.RED), (14, 10, gi.GREEN), (20, 18, gi.BLUE)):
        c.rect(6, y, 35, y + 1, s.line(gi.GREY[1]))
        c.rect(x, y - 2, x + 6, y + 3, s.line(col[1]))
        c.rect(x + 1, y - 1, x + 5, y + 2, s.ramp(*col)(x, y - 2, x + 6, y + 3))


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


# -------------------------------------------------------------- NewIcons ---

def n_bar(c, box, u0, u1, t1, sel):
    """ the bar at the lower edge of the glass; selected: another button """
    for t in range(3):
        box.face_line(c, t1 - t, u0, u1, gi.N_G204)
    for t in (0, 1):
        box.face_line(c, t1 - t, u0, u0 + 2, gi.N_GREEN)
        box.face_line(c, t1 - t, u0 + 4, u0 + 7, WHITE if sel else gi.N_YELLOW)
        box.face_line(c, t1 - t, u0 + 9, u0 + 12, gi.N_YELLOW if sel else WHITE)


def n_benchbar(c, sel):
    """ selected: the window has moved and the other button is active """
    def glass(c, box, u0, u1, t0, t1, sel):
        a = u0 + (5 if sel else 1)
        box.face_line(c, t0 + 1, a, a + 7, gi.N_LBLUE)
        for t in range(2, 7):
            box.face_line(c, t0 + t, a, a + 7, WHITE)
        n_bar(c, box, u0, u1, t1, sel)
    gi.n_monitor(c, glass, sel)


def n_prefs(c, sel):
    """ selected: the sliders have moved """
    def glass(c, box, u0, u1, t0, t1, sel):
        for t, a, b, col in ((2, 9, 3, gi.N_RED), (6, 3, 8, gi.N_YELLOW)):
            u = u0 + (b if sel else a)
            box.face_line(c, t0 + t, u0 + 1, u1 - 1, WHITE)
            for d in (-1, 0, 1):
                box.face_line(c, t0 + t + d, u, u + 2, col)
        n_bar(c, box, u0, u1, t1, sel)
    gi.n_monitor(c, glass, sel)


def n_appdb(c, sel):
    """ three layers with a program on each; selected: the top one lifts """
    base = gi.Box(9, 24, 8, 5, 5)
    gi.platform(c, 7, 33, 12, 5, base)
    for i, col in enumerate((gi.N_LBLUE, gi.N_YELLOW, gi.N_RED)):
        box = gi.Box(9, 24 - 7 * i - (2 if sel and i == 2 else 0), 8, 5, 5)
        box.draw(c, WHITE, gi.N_G102, gi.N_G204, edge=WHITE)
        for t in (2, 3, 4):
            box.face_line(c, t, 14, 19, col)


def n_editor(c, sel):
    """ selected: the pencil has moved """
    n_appdb(c, False)
    d = 2 if sel else 0
    pencil(c.put, 19 + d, 32 - d, gi.N_YELLOW, gi.N_G51, WHITE, 14)


def n_netstatus(c, sel):
    """ a small network on the glass; selected: the data has moved on """
    def glass(c, box, u0, u1, t0, t1, sel):
        for u in (u0 + 1, u1 - 4):
            for t in range(3, 7):
                box.face_line(c, t0 + t, u, u + 3, WHITE if t in (3, 6) else gi.N_YELLOW)
        for u in range(u0 + 5, u1 - 4):
            box.face_line(c, t0 + 5, u, u, WHITE if (u + (1 if sel else 0)) % 2 else gi.N_GREEN)
    gi.n_monitor(c, glass, sel)


gi.register('benchbar', pic_benchbar, m_benchbar, n_benchbar)
gi.register('prefs', pic_prefs, m_prefs, n_prefs)
gi.register('appdb', pic_appdb, m_appdb, n_appdb)
gi.register('editor', pic_editor, m_editor, n_editor)
gi.register('netstatus', pic_netstatus, m_netstatus, n_netstatus)

ROLES = ('drawer', 'benchbar', 'prefs', 'appdb', 'editor', 'netstatus', 'readme', 'license', 'install')
SAMPLES = (('Drawer', 'drawer', WBDRAWER, {}),
           ('BenchBar', 'benchbar', WBTOOL, {}),
           ('BenchBarPrefs', 'prefs', WBTOOL, {}),
           ('AppDb', 'appdb', WBTOOL, {}),
           ('AppDbEditor', 'editor', WBTOOL, {}),
           ('NetStatus', 'netstatus', WBTOOL, {}))

if __name__ == '__main__':
    gi.write_samples(os.path.join(ROOT, 'icons'), SAMPLES, ROLES)
