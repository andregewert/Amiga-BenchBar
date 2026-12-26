/**
 * @file motifs.c
 * @brief Built-in icons of the start menu and the bar (portable).
 *
 * Each motif is a text picture, its letters are the colours of palette[].
 * This file is the only source: "make motifs" (tools/menuicons.py) reads it
 * and writes an enlarged preview to build/motifs.png.
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
 */
#include "motifs.h"

/** A colour of the text pictures. */
struct Colour {
    char letter;    /**< its letter */
    Argb argb;      /**< the colour */
};

/** The colours; every other letter is transparent. */
static const struct Colour palette[] = {
    { 'K', 0xFF282830U },   /* outlines */
    { 'D', 0xFF60606CU },   /* dark grey */
    { 'G', 0xFF9C9CA8U },   /* grey */
    { 'L', 0xFFD8D8E0U },   /* light grey */
    { 'W', 0xFFFFFFFFU },   /* white */
    { 'N', 0xFF183898U },   /* dark blue */
    { 'B', 0xFF3868D8U },   /* blue */
    { 'S', 0xFF90B8F0U },   /* sky */
    { 'R', 0xFFD82828U },   /* red */
    { 'P', 0xFFF89088U },   /* light red */
    { 'M', 0xFF901018U },   /* dark red */
    { 'E', 0xFF28A838U },   /* green */
    { 'F', 0xFF90E090U },   /* light green */
    { 'H', 0xFF106820U },   /* dark green */
    { 'Y', 0xFFF8D048U },   /* yellow */
    { 'C', 0xFFFFF0B0U },   /* cream */
    { 'O', 0xFFD89028U },   /* ochre */
    { 'T', 0xFF805018U },   /* brown */
};

/** The pictures, in the order of enum Motif. */
static const char pictures[MOTIF_COUNT][MOTIF_SIZE * MOTIF_SIZE + 1] = {
    /* start */
    "................"
    "KKKKKKKKKKKKKKKK"
    "KSSSSSSSSSSSSSSK"
    "KSSKKKKKKKKKSSSK"
    "KSSKBBBBBBBKSSBK"
    "KSSKWWWWWWWKSBBK"
    "KSSKWDDDDWWKSBBK"
    "KSBKWWWWWWWKBBBK"
    "KSBKKKKKKKKKBBBK"
    "KBBBBBBBBBBBBBBK"
    "KWWWWWWWWWWWWWWK"
    "KLEEELBBBBLGGGLK"
    "KLEEELBBBBLGGGLK"
    "KGGGGGGGGGGGGGGK"
    "KKKKKKKKKKKKKKKK"
    "................",
    /* window */
    "................"
    "................"
    ".KKKKKKKKKKKKKK."
    ".KWBBBBBBBBBSSK."
    ".KBNNNNNNNNNSSK."
    ".KKKKKKKKKKKKKK."
    ".KWWWWWWWWWWWLK."
    ".KWWWWWWWWWWWLK."
    ".KWWWWWWWWWWWLK."
    ".KWWWWWWWWWWWLK."
    ".KWWWWWWWWWWWLK."
    ".KWWWWWWWWWWWLK."
    ".KWWWWWWWWWWLLK."
    ".KLLLLLLLLLLLLK."
    ".KKKKKKKKKKKKKK."
    "................",
    /* utility */
    "..KKKKKKKKKKKK.."
    "..KWWWWWWWWWGK.."
    "..KWKKKKKKKKGK.."
    "..KWKFFFFFFKGK.."
    "..KWKFFFFHFKGK.."
    "..KWKKKKKKKKGK.."
    "..KWLLLLLLLLGK.."
    "..KWBBLBBLRRGK.."
    "..KWNNLNNLMMGK.."
    "..KWLLLLLLLLGK.."
    "..KWDDLDDLDDGK.."
    "..KWKKLKKLKKGK.."
    "..KWLLLLLLLLGK.."
    "..KWDDLDDLDDGK.."
    "..KGGGGGGGGGGK.."
    "..KKKKKKKKKKKK..",
    /* development */
    "................"
    "....KKKKKKK....."
    "KKKKWWWWWWWKK..."
    "KWLKWLLLLLLLLKK."
    "KWLKLLLLLLLLGGGK"
    "KLGKLGGGGGGKKGDK"
    "KGDKGGGGGDK..KDK"
    "KKKKKKKKKKK...KK"
    ".....KYOTK......"
    ".....KYOTK......"
    ".....KYOTK......"
    ".....KYOTK......"
    ".....KYOTK......"
    ".....KYOTK......"
    ".....KOOTK......"
    ".....KKKKK......",
    /* education */
    "................"
    ".......KK......."
    ".....KKBBKK....."
    "...KKBBBBBBKK..."
    ".KKBBBBBBBBBBKK."
    "KBBBBBBYYBBBBBBK"
    ".KKBBBBBBYYBBKK."
    "...KKBBBBBBYK..."
    "...KNKKBBKKYK..."
    "...KNNNKKNNYK..."
    "...KNNNNNNNYK..."
    "...KNNNNNNNYK..."
    "....KKNNNNKYYK.."
    "......KKKK.YOY.."
    "...........YOY.."
    "...........Y.Y..",
    /* game */
    "......KKKK......"
    ".....KPPRRK....."
    "....KPPRRRRK...."
    "....KPRRRRMK...."
    "....KRRRRMMK...."
    ".....KRRMMK....."
    "......KKKK......"
    "......KLGK......"
    "......KLGK......"
    "......KLGK......"
    "..KKKKKLGKKKKK.."
    ".KDDDDKKKKDDRRK."
    ".KDGGGGGGGGRRMK."
    ".KDDDDDDDDDDDDK."
    ".KKKKKKKKKKKKKK."
    "................",
    /* graphics */
    ".....KKKKKK....."
    "...KKCCCCCCKK..."
    "..KCCRRCCBBCCK.."
    ".KCCCRRCCBBCCCK."
    ".KCCCCCCCCCCCCK."
    "KCEECCCCCCCYYCCK"
    "KCEECCCCCCCYYCCK"
    "KCCCCCCCCCCCCCCK"
    "KCCCCCCCKKKCCCK."
    "KCNNCCCK...KKK.."
    "KCNNCCCK........"
    ".KCCCCCOK......."
    ".KCCRRCCOK......"
    "..KCRRCCOK......"
    "...KKOOOK......."
    ".....KKK........",
    /* network */
    ".....KKKKKK....."
    "...KKSSEEBBKK..."
    "..KSSSEEEEBBBK.."
    ".KSSWEEEEEBBBBK."
    ".KSSEEEEEBBEEBK."
    "KSSSEEEEBBBEEEBK"
    "KSSBBEEBBBBBEEBK"
    "KSBBBBEEBBBBBBBK"
    "KBBBBBEEEEBBBBNK"
    "KBBBBBEEEEEBBBNK"
    "KBBBBBBEEEEBBNNK"
    ".KBBBBBEEEBBBNK."
    ".KBBBBBEEBBBNNK."
    "..KBBBBHBBBNNK.."
    "...KKBBBBNNKK..."
    ".....KKKKKK.....",
    /* office */
    "..KKKKKKKKK....."
    "..KWWWWWWWKK...."
    "..KWNNNNWWKWK..."
    "..KWWWWWWWKKKK.."
    "..KWDDDDWWWWLK.."
    "..KWWWWWWWWWLK.."
    "..KWDDDDDDDWLK.."
    "..KWWWWWWWWWLK.."
    "..KWWWWWWRRWLK.."
    "..KWWWWWWRRWLK.."
    "..KWBBWEEWRRLK.."
    "..KWBBWEEWRRLK.."
    "..KWBBWEEWRRLK.."
    "..KWWWWWWWWWLK.."
    "..KLLLLLLLLLLK.."
    "..KKKKKKKKKKKK..",
    /* science */
    ".....KKKKKK....."
    ".....KWLLGK....."
    "......KWGK......"
    "......KWGK......"
    "......KWGK......"
    "......KWGK......"
    ".....KWLLGK....."
    ".....KWLLGK....."
    "....KWLLLLGK...."
    "....KFFFFFEK...."
    "...KFFEEEEEEK..."
    "..KFFEEWEEEEHK.."
    "..KFEEEEEEWEHK.."
    ".KFEEEWEEEEEHHK."
    ".KEEEEEEEEHHHHK."
    "..KKKKKKKKKKKK..",
    /* media */
    "......KKKKKKKKK."
    "......KNBBBBBNK."
    "......KNBBBBNNK."
    "......KNKKKKKNK."
    "......KNK...KNK."
    "......KNK...KNK."
    "......KNK...KNK."
    "......KNK...KNK."
    "......KNK...KNK."
    "..KKKKKNK.KKKNK."
    ".KSBBBNNKKSBBNK."
    "KSBBBNNNKSBBNNNK"
    "KBBBNNNNKBBNNNNK"
    "KBBNNNNKKBNNNNK."
    ".KNNNNK..KNNKK.."
    "..KKKK....KK....",
    /* system */
    "...K..K..K..K..."
    "...G..G..G..G..."
    "..KKKKKKKKKKKK.."
    "KGKDDDDDDDDDDKGK"
    "..KDKKKKKKKKDK.."
    "..KDKLLLLLLKDK.."
    "KGKDKLWWWLGKDKGK"
    "..KDKLWLLLGKDK.."
    "..KDKLWLLLGKDK.."
    "KGKDKLLLLGGKDKGK"
    "..KDKLLGGGGKDK.."
    "..KDKKKKKKKKDK.."
    "KGKDDDDDDDDDDKGK"
    "..KKKKKKKKKKKK.."
    "...G..G..G..G..."
    "...K..K..K..K...",
    /* settings */
    "................"
    "KKKKKKKKKKKKKKKK"
    "KWWWWWWWWWWWWWWK"
    "KWWWWWWWWKKKKWLK"
    "KWDDDDDDDKPRKDLK"
    "KWWWWWWWWKRMKWLK"
    "KWWWWWWWWKKKKWLK"
    "KWWKKKKWWWWWWWLK"
    "KWDKFEKDDDDDDWLK"
    "KWWKEHKWWWWWWWLK"
    "KWWKKKKWKKKKWWLK"
    "KWWWWWWWKSBKWWLK"
    "KWDDDDDDKBNKDWLK"
    "KWWWWWWWKKKKWLLK"
    "KLLLLLLLLLLLLLLK"
    "KKKKKKKKKKKKKKKK",
    /* other */
    "................"
    ".TTTTTT........."
    "TOOOOOOT........"
    "TOOOOOOOTTTTTTT."
    "TOOOOOOOOOOOOOOT"
    "TTTTTTTTTTTTTTTT"
    "TCCCCCCCCCCCCCCT"
    "TCYYYYYYYYYYYYOT"
    "TCYYYYYYYYYYYYOT"
    "TCYYYYYYYYYYYYOT"
    "TYYYYYYYYYYYYYOT"
    "TYYYYYYYYYYYOOOT"
    "TYYYYYYYOOOOOOOT"
    "TOOOOOOOOOOOOOOT"
    "TTTTTTTTTTTTTTTT"
    "................",
    /* run */
    "................"
    "KKKKKKKKKKKKKKKK"
    "KWBBBBBBBBBBBSSK"
    "KBNNNNNNNNNNNSSK"
    "KKKKKKKKKKKKKKKK"
    "KLKKKKKKKKKKKKLK"
    "KLKWWKKKKKKKKKLK"
    "KLKKWWKKKKKKKKLK"
    "KLKKKWWKKKKKKKLK"
    "KLKKKWWKKKKKKKLK"
    "KLKKWWKKKKKKKKLK"
    "KLKWWKKYYYYYKKLK"
    "KLKKKKKYYYYYKKLK"
    "KLLLLLLLLLLLLLLK"
    "KKKKKKKKKKKKKKKK"
    "................",
    /* preferences */
    "......KKKK......"
    "......KWLK......"
    "..KKK.KWLK.KKK.."
    "..KWWKKWLKKLGK.."
    "..KWLLLLLLLLGK.."
    "...KLLLLLLLGK..."
    "KKKKLLKKKKLGKKKK"
    "KWWLLLK..KLGGGGK"
    "KLLLLLK..KGGGGDK"
    "KKKKLLKKKKGGKKKK"
    "...KLLLGGGGGK..."
    "..KLLLGGGGGGDK.."
    "..KLGKKGGKKGDK.."
    "..KKK.KGDK.KKK.."
    "......KGDK......"
    "......KKKK......",
    /* restart */
    "................"
    ".....KKKKK..KK.."
    "...KKFFEEEKKFK.."
    "..KFFEEEEEEFEK.."
    ".KFEEEKKKEEEEK.."
    ".KFEKK..KEEEEK.."
    "KFEEK..KEEEEEK.."
    "KFEK...KKKKKKK.."
    "KFEK............"
    "KEEK.......KKK.."
    "KEEEK.....KEEEK."
    ".KEEKK...KKEEK.."
    ".KEEEEKKKEEEHK.."
    "..KEEEEEEEEHK..."
    "...KKEEEEHKK...."
    ".....KKKKK......"
};

void motif_pixels(int motif, Argb *out)
{
    const char *p = pictures[motif];
    char last = 0;
    Argb colour = 0;
    unsigned int i;

    for (; *p; p++) {
        if (*p != last) {
            last = *p;
            colour = 0;
            for (i = 0; i < sizeof palette / sizeof *palette; i++) {
                if (palette[i].letter == last) colour = palette[i].argb;
            }
        }
        *out++ = colour;
    }
}
