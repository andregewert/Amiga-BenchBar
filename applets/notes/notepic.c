/**
 * @file notepic.c
 * @brief The picture of Notes (portable).
 */
#include "notepic.h"

#define OUTLINE 0xFF202020U     /**< the outline */
#define PAPER   0xFFFFE050U     /**< the note */
#define STRIP   0xFFF0B828U     /**< its upper edge, where it sticks */
#define FOLD    0xFFFFF4B8U     /**< the folded corner */
#define INK     0xFF404868U     /**< the writing */

/**
 * @brief The colour of a pixel of the empty note.
 * @param x Column in the note.
 * @param y Line in the note.
 * @param n Width and height of the note.
 * @param fold Width and height of the folded corner, at the lower right.
 * @param strip Height of the upper edge.
 * @return The colour, 0 outside.
 */
static unsigned int paper(int x, int y, int n, int fold, int strip)
{
    int corner = x + y - (2 * n - 2 - fold);    /* 0 on the line of the fold */

    if (x < 0 || y < 0 || x >= n || y >= n || corner > 0) return 0;
    if (!x || !y || x == n - 1 || y == n - 1 || !corner) return OUTLINE;
    if (x >= n - 1 - fold && y >= n - 1 - fold)
        return x == n - 1 - fold || y == n - 1 - fold ? OUTLINE : FOLD;
    return y <= strip ? STRIP : PAPER;
}

void note_picture(int written, int size, unsigned int *pixels)
{
    int edge = size / 16, n = size - 2 * edge, fold = n / 3, strip = size / 8;
    int thick = size / 16, step = size / 8 + (size == 24), margin = 1 + size / 12;
    int x, y;

    for (y = 0; y < size; y++) {
        for (x = 0; x < size; x++) {
            int px = x - edge, py = y - edge, line = py - strip - 1 - thick;
            unsigned int c = paper(px, py, n, fold, strip);

            if (written && line >= 0 && line % step < thick && px >= margin) {
                int k = line / step, end = n - margin - (k % 2 ? n / 5 : 0);

                /* not on the last lines, nor on the corner */
                if (py + thick < n - margin && px < (py >= n - 2 - fold ? n - 2 - fold - thick : end))
                    c = INK;
            }
            *pixels++ = c;
        }
    }
}
