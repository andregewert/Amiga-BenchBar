/**
 * @file badge.c
 * @brief The small number on a button that stands for several windows (portable).
 */
#include <string.h>

#include "badge.h"

#define LEFT 0x80000000UL   /**< the left column of a mask */
#define PAD_MAX 6           /**< most space beside the digits, so that everything fits */

/** Digits with 3 x 5 dots; the lowest bit is the right column. */
static const unsigned char small_digits[10][5] = {
    { 7, 5, 5, 5, 7 }, { 2, 6, 2, 2, 7 }, { 7, 1, 7, 4, 7 }, { 7, 1, 7, 1, 7 }, { 5, 5, 7, 1, 1 },
    { 7, 4, 7, 1, 7 }, { 7, 4, 7, 5, 7 }, { 7, 1, 1, 2, 2 }, { 7, 5, 7, 5, 7 }, { 7, 5, 7, 1, 7 }
};

/** The same in bold, 5 x 5 dots: made from the others, the holes would be filled. */
static const unsigned char bold_digits[10][5] = {
    { 14, 27, 27, 27, 14 }, { 6, 14, 6, 6, 15 }, { 30, 3, 14, 24, 31 }, { 30, 3, 14, 3, 30 },
    { 27, 27, 31, 3, 3 }, { 31, 24, 30, 3, 30 }, { 14, 24, 30, 27, 14 }, { 31, 3, 6, 12, 12 },
    { 14, 27, 14, 27, 14 }, { 14, 27, 15, 3, 14 }
};

/** Digits with 5 x 7 dots; in bold each dot becomes two. */
static const unsigned char large_digits[10][7] = {
    { 14, 17, 17, 17, 17, 17, 14 }, { 4, 12, 4, 4, 4, 4, 14 }, { 14, 17, 1, 2, 4, 8, 31 },
    { 14, 17, 1, 6, 1, 17, 14 }, { 2, 6, 10, 18, 31, 2, 2 }, { 31, 16, 30, 1, 1, 17, 14 },
    { 14, 16, 30, 17, 17, 17, 14 }, { 31, 1, 2, 4, 4, 8, 8 }, { 14, 17, 17, 14, 17, 17, 14 },
    { 14, 17, 17, 15, 1, 1, 14 }
};

/**
 * @brief The dots of a digit in a row.
 * @param digit The digit.
 * @param row The row.
 * @param large Whether it is a large one.
 * @param bold Whether it is bold.
 * @return The dots, the lowest bit is the right column.
 */
static unsigned long digit_row(int digit, int row, int large, int bold)
{
    unsigned long bits;

    if (!large) return bold ? bold_digits[digit][row] : small_digits[digit][row];
    bits = large_digits[digit][row];
    return bold ? bits << 1 | bits : bits;
}

/**
 * @brief Free columns at both sides of a row of a round area.
 * @param y The row.
 * @param h Number of rows, the diameter.
 * @return Their number at each side.
 */
static int round_inset(int y, int h)
{
    int i, dy = 2 * y + 1 - h;

    for (i = 0; i < h / 2; i++) {
        int dx = 2 * i + 1 - h;

        if (dx * dx + dy * dy <= h * h) break;
    }
    return i;
}

/**
 * @brief Divide the edge of the area into a light and a dark part.
 * @param b The picture with its area.
 */
static void make_frame(Badge *b)
{
    int y;

    for (y = 0; y < b->height; y++) {
        unsigned long row = b->area[y];
        unsigned long above = y ? b->area[y - 1] : 0, below = y < b->height - 1 ? b->area[y + 1] : 0;

        /* dots without a neighbour at that side */
        b->light[y] = row & ~(above & row >> 1);
        b->dark[y] = row & ~(below & row << 1) & ~b->light[y];
    }
}

void badge_make(Badge *b, int count, int large, const Theme *theme)
{
    const ThemeLook *look = &theme->look[EL_BADGE];
    int bold = look->style & STYLE_BOLD, italic = look->style & STYLE_ITALIC;
    int rows = large ? 7 : 5, digit = large ? (bold ? 6 : 5) : bold ? 5 : 3;
    int outline = look->style & STYLE_OUTLINE ? 1 : 0, shadow = !outline && (look->style & STYLE_SHADOW);
    int slant = italic ? (rows - 1) / 3 : 0, line = look->frame == FRAME_NONE ? 0 : 1;
    int pad = look->pad_x > PAD_MAX ? PAD_MAX : look->pad_x;
    int text, x, y, i;

    memset(b, 0, sizeof *b);
    if (count > 99) count = 99;
    text = (count > 9 ? 2 * digit + 1 : digit) + slant;
    b->height = rows + 2 + 2 * line + 2 * outline + (shadow ? 1 : 0);
    b->width = text + 2 * pad + 2 * line + 2 * outline + (shadow ? 1 : 0);
    if (theme->badge_round && b->width < b->height) b->width = b->height;
    x = (b->width - text - (shadow ? 1 : 0)) / 2;
    y = 1 + line + outline;

    for (i = 0; i < rows; i++) {
        unsigned long bits = digit_row(count % 10, i, large, bold);

        if (count > 9) bits |= digit_row(count / 10, i, large, bold) << (digit + 1);
        /* the upper rows of italic digits are further to the right */
        if (italic) bits <<= slant - (rows - 1 - i) / 3;
        b->text[y + i] = bits << (BADGE_WIDTH - x - text);
    }
    for (i = 0; i < b->height; i++) {
        int inset = theme->badge_round ? round_inset(i, b->height) : 0;
        unsigned long wide = i ? b->text[i - 1] : 0;

        b->area[i] = (LEFT >> inset) * 2 - (LEFT >> (b->width - 1 - inset));
        if (shadow) b->effect[i] = wide >> 1;
        if (outline) {
            wide |= b->text[i] | (i < b->height - 1 ? b->text[i + 1] : 0);
            b->effect[i] = wide | wide << 1 | wide >> 1;
        }
        b->effect[i] &= ~b->text[i];
    }
    if (line) make_frame(b);
}
