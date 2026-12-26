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
    { 'k', 0x70282830U },   /* their soft edge, only visible with many colours */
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
    "....kKKKKKKk...."
    "..kKKFFFFFFKKk.."
    ".kKFFFEEEEEEEKk."
    ".KFFEEEWWEEEEHK."
    "kKFEWEEWWEEWEHKk"
    "KFFWWEEWWEEWWEHK"
    "KFEWWEEWWEEWWEHK"
    "KFEWWEEWWEEWWEHK"
    "KFEWWEEEEEEWWEHK"
    "KFEWWEEEEEEWWEHK"
    "KFEEWWEEEEWWEHHK"
    "kKEEEWWWWWWEEHKk"
    ".KEEEEWWWWEEHHK."
    ".kKEEEEEEEHHHKk."
    "..kKKHHHHHHKKk.."
    "....kKKKKKKk....",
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

/** The start button, 24 pixels wide and high. */
static const char start24[24][25] = {
    /* start24 */
    ".........KKKKKK.........",
    ".......KKFFFFFFKK.......",
    ".....KKFFFFFFFFFEKK.....",
    "....KFFFFEEEEEEFEEEK....",
    "...KFFFEEEEWWEEEEEEEK...",
    "..KFFFEEEEEWWEEEEEEEEK..",
    "..KFFEEWWEEWWEEWWEEEEK..",
    ".KFFEEWWWEEWWEEWWWEEEEK.",
    ".KFFEEWWEEEWWEEEWWEEHHK.",
    "KFFEEWWWEEEWWEEEWWWEEHHK",
    "KFFEEWWEEEEWWEEEEWWEEHHK",
    "KFFEEWWEEEEWWEEEEWWEEHHK",
    "KFFEEWWEEEEEEEEEEWWEEHHK",
    "KFFEEWWWEEEEEEEEWWWEEHHK",
    "KFFEEEWWEEEEEEEEWWEEEHHK",
    ".KFFEEWWWWEEEEWWWWEEHHK.",
    ".KEEEEEWWWWWWWWWWEEEHHK.",
    "..KEEEEEEWWWWWWEEEEHHK..",
    "..KEEEEEEEEEEEEEEEHHHK..",
    "...KEEEEEEEEEEEEEHHHK...",
    "....KEEEHEEEEEEHHHHK....",
    ".....KKEHHHHHHHHHKK.....",
    ".......KKHHHHHHKK.......",
    ".........KKKKKK........."
};

/** The start button, 32 pixels wide and high. */
static const char start32[32][33] = {
    /* start32 */
    ".............KKKKKK.............",
    "..........KKKFFFFFFKKK..........",
    "........KKFFFFFFFFFFFFKK........",
    "......KKFFFFFFFFFFFFFFEEKK......",
    ".....KFFFFFEEEEEEEEEEEEEEEK.....",
    "....KFFFFEEEEEWWWWEEEEEEEEEK....",
    "...KFFFFEEEEEEWWWWEEEEEEEEEEK...",
    "...KFFFEEWWEEEWWWWEEEWWEEEEEK...",
    "..KFFFEEWWWWEEWWWWEEWWWWEEEEEK..",
    "..KFFEEWWWWWEEWWWWEEWWWWWEEEEK..",
    ".KFFFEEWWWWEEEWWWWEEEWWWWEEEHHK.",
    ".KFFEEWWWWEEEEWWWWEEEEWWWWEEHHK.",
    ".KFFEEWWWWEEEEWWWWEEEEWWWWEEHHK.",
    "KFFFEEWWWEEEEEWWWWEEEEEWWWEEHHHK",
    "KFFFEEWWWEEEEEWWWWEEEEEWWWEEHHHK",
    "KFFFEEWWWEEEEEEEEEEEEEEWWWEEHHHK",
    "KFFFEEWWWEEEEEEEEEEEEEEWWWEEHHHK",
    "KFFFEEWWWWEEEEEEEEEEEEWWWWEEHHHK",
    "KFFFEEWWWWEEEEEEEEEEEEWWWWEEHHHK",
    ".KFFEEEWWWWEEEEEEEEEEWWWWEEEHHK.",
    ".KFFEEEWWWWWEEEEEEEEWWWWWEEEHHK.",
    ".KFFEEEEWWWWWWEEEEWWWWWWEEEHHHK.",
    "..KEEEEEEWWWWWWWWWWWWWWEEEEHHK..",
    "..KEEEEEEEEWWWWWWWWWWEEEEEHHHK..",
    "...KEEEEEEEEEWWWWWWEEEEEEHHHK...",
    "...KEEEEEEEEEEEEEEEEEEEEHHHHK...",
    "....KEEEEEEEEEEEEEEEEEEHHHHK....",
    ".....KEEEEEEEEEEEEEEEHHHHHK.....",
    "......KKEEHHHHHHHHHHHHHHKK......",
    "........KKHHHHHHHHHHHHKK........",
    "..........KKKHHHHHHKKK..........",
    ".............KKKKKK............."
};

/**
 * @brief The colour of a letter.
 * @param letter The letter.
 * @return The colour, 0 for transparent.
 */
static Argb colour_of(char letter)
{
    unsigned int i;

    for (i = 0; i < sizeof palette / sizeof *palette; i++) {
        if (palette[i].letter == letter) return palette[i].argb;
    }
    return 0;
}

/**
 * @brief Translate letters into pixels.
 * @param p The letters.
 * @param n Their number.
 * @param[out] out The pixels.
 */
static void translate(const char *p, int n, Argb *out)
{
    char last = 0;
    Argb colour = 0;

    for (; n > 0; n--, p++) {
        if (*p != last) {
            last = *p;
            colour = colour_of(last);
        }
        *out++ = colour;
    }
}

void motif_pixels(int motif, Argb *out)
{
    translate(pictures[motif], MOTIF_SIZE * MOTIF_SIZE, out);
}

int motif_large(int motif, int size, Argb *out)
{
    int y;

    if (motif != MOTIF_START || (size != 24 && size != 32)) return 0;
    for (y = 0; y < size; y++) translate(size == 24 ? start24[y] : start32[y], size, out + y * size);
    return 1;
}
