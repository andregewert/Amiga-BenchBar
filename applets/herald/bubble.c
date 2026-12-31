/**
 * @file bubble.c
 * @brief The picture of HeraldCenter, and the answer it depends on (portable).
 */
#include "bubble.h"

#define OUTLINE    0xFF202020U      /**< colour of the outline */
#define PAPER      0xFFFFFFFFU      /**< bubble without unread messages, and the digits */
#define DOTS       0xFF606870U      /**< the three dots */
#define ALERT      0xFFD84818U      /**< bubble with unread messages */
#define GREY       0xFFB0B0B0U      /**< bubble without Herald */
#define GREY_LINE  0xFF707070U      /**< its outline */
#define DIGIT_W    5                /**< width of a digit */
#define DIGIT_H    7                /**< height of a digit */
#define PLUS       3                /**< width and height of the plus sign */
#define UNREAD_MAX 9999             /**< larger numbers are not told apart */

/** The digits 1 to 9, one byte per line, the highest of five bits is at the left. */
static const unsigned char digits[9][DIGIT_H] = {
    { 0x04, 0x0C, 0x1C, 0x0C, 0x0C, 0x0C, 0x1E },
    { 0x0E, 0x1B, 0x03, 0x06, 0x0C, 0x18, 0x1F },
    { 0x1E, 0x03, 0x03, 0x0E, 0x03, 0x03, 0x1E },
    { 0x06, 0x0E, 0x16, 0x16, 0x1F, 0x06, 0x06 },
    { 0x1F, 0x18, 0x1E, 0x03, 0x03, 0x1B, 0x0E },
    { 0x0E, 0x18, 0x1E, 0x1B, 0x1B, 0x1B, 0x0E },
    { 0x1F, 0x03, 0x06, 0x06, 0x0C, 0x0C, 0x0C },
    { 0x0E, 0x1B, 0x1B, 0x0E, 0x1B, 0x1B, 0x0E },
    { 0x0E, 0x1B, 0x1B, 0x1B, 0x0F, 0x03, 0x0E }
};

/** Measures of a bubble. It is as wide as the picture. */
typedef struct Shape {
    int size;       /**< width of the picture */
    int top;        /**< upper edge */
    int height;     /**< height without the tail */
    int radius;     /**< radius of the corners */
    int tail;       /**< height of the tail */
    int tail_x;     /**< its left edge */
} Shape;

int bubble_number(const char *text)
{
    int n = 0;

    if (!text || !*text) return 0;
    for (; *text; text++) {
        if (*text < '0' || *text > '9') return 0;
        n = 10 * n + *text - '0';
        if (n > UNREAD_MAX) n = UNREAD_MAX;
    }
    return n;
}

/**
 * @brief Test whether a pixel belongs to the bubble.
 * @param s The bubble.
 * @param x The column.
 * @param y The line.
 * @return Non-zero if it does.
 */
static int inside(const Shape *s, int x, int y)
{
    int dx, dy, d = 2 * s->radius;

    y -= s->top;
    if (x < 0 || x >= s->size || y < 0) return 0;
    if (y >= s->height) {
        y -= s->height;
        return y < s->tail && x >= s->tail_x && x <= s->tail_x + s->tail - y;
    }
    /* distance from the centre of the nearest corner, in half pixels */
    dx = 2 * x + 1 < d ? d - 2 * x - 1 : 2 * (s->size - x) - 1 < d ? d - 2 * (s->size - x) + 1 : 0;
    dy = 2 * y + 1 < d ? d - 2 * y - 1 : 2 * (s->height - y) - 1 < d ? d - 2 * (s->height - y) + 1 : 0;
    return !dx || !dy || dx * dx + dy * dy <= d * d;
}

/**
 * @brief Fill a square.
 * @param pixels The picture.
 * @param size Its width.
 * @param x Left edge.
 * @param y Upper edge.
 * @param n Width and height.
 * @param colour The colour.
 */
static void fill(unsigned int *pixels, int size, int x, int y, int n, unsigned int colour)
{
    int i, k;

    for (i = 0; i < n; i++) {
        for (k = 0; k < n; k++) pixels[(y + i) * size + x + k] = colour;
    }
}

/**
 * @brief Write the number into the middle of the bubble.
 * @param s The bubble.
 * @param unread The number, at least 1.
 * @param[in,out] pixels The picture.
 */
static void draw_number(const Shape *s, int unread, unsigned int *pixels)
{
    int scale = s->size < 24 ? 1 : 2, more = unread > 9;
    int left = (s->size - scale * (DIGIT_W + (more ? 1 + PLUS : 0))) / 2;
    int top = s->top + (s->height - scale * DIGIT_H) / 2, x, y;

    for (y = 0; y < DIGIT_H; y++) {
        for (x = 0; x < DIGIT_W; x++) {
            if (digits[more ? 8 : unread - 1][y] >> (DIGIT_W - 1 - x) & 1)
                fill(pixels, s->size, left + scale * x, top + scale * y, scale, PAPER);
        }
    }
    if (!more) return;
    left += scale * (DIGIT_W + 1);
    top += scale * (DIGIT_H - PLUS) / 2;
    for (x = 0; x < PLUS; x++) {
        fill(pixels, s->size, left + scale * x, top + scale, scale, PAPER);
        fill(pixels, s->size, left + scale, top + scale * x, scale, PAPER);
    }
}

void bubble_picture(int unread, int size, unsigned int *pixels)
{
    static const Shape shapes[3] = {
        { 16, 1, 11, 4, 3, 3 }, { 24, 1, 18, 6, 4, 5 }, { 32, 2, 23, 7, 6, 6 }
    };
    const Shape *s = &shapes[size < 24 ? 0 : size < 32 ? 1 : 2];
    unsigned int line = unread == BUBBLE_OFF ? GREY_LINE : OUTLINE;
    unsigned int body = unread == BUBBLE_OFF ? GREY : unread ? ALERT : PAPER;
    int x, y, n = size / 8, i;

    for (y = 0; y < size; y++) {
        for (x = 0; x < size; x++) {
            int edge = !inside(s, x - 1, y) || !inside(s, x + 1, y) || !inside(s, x, y - 1) || !inside(s, x, y + 1);

            pixels[y * size + x] = !inside(s, x, y) ? 0 : edge ? line : body;
        }
    }
    if (unread > 0) draw_number(s, unread, pixels);
    for (i = -1; !unread && i <= 1; i++)
        fill(pixels, size, (size - n) / 2 + 2 * n * i, s->top + (s->height - n) / 2, n, DOTS);
}
