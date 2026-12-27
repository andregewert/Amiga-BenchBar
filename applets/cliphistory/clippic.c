/**
 * @file clippic.c
 * @brief The picture of ClipHistory (portable).
 */
#include "clippic.h"

#define OUTLINE 0xFF202020U     /**< the outlines */
#define BOARD   0xFFB87838U     /**< the board */
#define PAPER   0xFFFFFFFFU     /**< the paper */
#define CLAMP   0xFFB8C0C8U     /**< the clamp */
#define SHINE   0xFFF0F4F8U     /**< a bright line on the clamp */
#define INK     0xFF3C78D8U     /**< the writing */

/** Places of the parts for a size: left, top, right and bottom edge, inclusive. */
typedef struct Drawing {
    int board[4];       /**< the board with its outline */
    int paper[4];       /**< the paper */
    int clamp[4];       /**< the clamp with its outline */
    int knob[4];        /**< its upper part */
    int line;           /**< upper edge of the first line of writing */
    int step;           /**< distance of the lines */
    int thick;          /**< their height */
} Drawing;

/** The drawings for 16, 24 and 32 pixels. */
static const Drawing drawings[3] = {
    { { 2, 1, 13, 15 }, { 4, 3, 11, 13 }, { 5, 1, 10, 3 }, { 6, 0, 9, 1 }, 6, 2, 1 },
    { { 3, 2, 20, 23 }, { 5, 5, 18, 21 }, { 7, 2, 16, 6 }, { 10, 0, 13, 2 }, 9, 3, 1 },
    { { 4, 3, 27, 31 }, { 7, 6, 24, 28 }, { 9, 3, 22, 8 }, { 13, 0, 18, 3 }, 12, 4, 2 }
};

/**
 * @brief Fill a box.
 * @param pixels The picture.
 * @param size Its width and height.
 * @param box Its edges.
 * @param inset By how much it is smaller on all sides.
 * @param colour The colour.
 */
static void fill(unsigned int *pixels, int size, const int *box, int inset, unsigned int colour)
{
    int x, y;

    for (y = box[1] + inset; y <= box[3] - inset; y++) {
        for (x = box[0] + inset; x <= box[2] - inset; x++) pixels[y * size + x] = colour;
    }
}

void clip_picture(int written, int size, unsigned int *pixels)
{
    const Drawing *d = &drawings[size / 8 - 2];
    int line[4], i, y;

    for (i = 0; i < size * size; i++) pixels[i] = 0;
    fill(pixels, size, d->board, 0, OUTLINE);
    fill(pixels, size, d->board, 1, BOARD);
    fill(pixels, size, d->paper, 0, PAPER);
    fill(pixels, size, d->knob, 0, OUTLINE);
    fill(pixels, size, d->clamp, 0, OUTLINE);
    fill(pixels, size, d->clamp, 1, CLAMP);
    line[0] = d->clamp[0] + 1;
    line[1] = line[3] = d->clamp[1] + 1;
    line[2] = d->clamp[2] - 1;
    if (size > 16) fill(pixels, size, line, 0, SHINE);
    if (!written) return;
    for (i = 0, y = d->line; y + d->thick <= d->paper[3]; i++, y += d->step) {
        line[0] = d->paper[0] + 1 + size / 32;
        line[1] = y;
        line[2] = d->paper[2] - 1 - size / 32 - (i % 3 == 2 ? size / 6 : i % 3 == 1 ? size / 16 : 0);
        line[3] = y + d->thick - 1;
        fill(pixels, size, line, 0, INK);
    }
}
