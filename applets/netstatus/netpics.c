/**
 * @file netpics.c
 * @brief The pictures of NetStatus (portable).
 */
#include <stddef.h>

#include "netpics.h"

#define OUTLINE   0xFF202020U     /**< colour of the outlines */
#define CASE      0xFFE0E0D8U     /**< colour of the cases */
#define SMALL     16    /**< size of the picture that is drawn as a text */
#define MARK_SIZE 7     /**< width and height of its marks, in the lower right corner */

/** Two computers: k outline, s screen, l bright line on it. */
static const char *const computers[SMALL] = {
    "......kkkkkkkkkk",
    "......klllllllsk",
    "......kssssssssk",
    "......kssssssssk",
    "......kssssssssk",
    "kkkkkkkkkkkssssk",
    "kllllllllskssssk",
    "kssssssssskkkkkk",
    "kssssssssskkk...",
    "ksssssssssk.....",
    "ksssssssssk.....",
    "ksssssssssk.....",
    "kkkkkkkkkkk.....",
    "....kkk.........",
    "..kkkkkkk.......",
    "................"
};

/** The marks: k outline, m colour of the mark; NULL for none. */
static const char *const marks[NET_STATES][MARK_SIZE] = {
    { NULL },                                                                           /* NET_NOSTACK */
    { "mm...mm", "mmm.mmm", ".mmmmm.", "..mmm..", ".mmmmm.", "mmm.mmm", "mm...mm" },    /* NET_DOWN */
    { ".kkkkk.", "kmmmmmk", "kmmmmmk", "kmmmmmk", "kmmmmmk", "kmmmmmk", ".kkkkk." },    /* NET_UP */
    { ".kkkkk.", "kmmmmmk", "kmmmmmk", "kmmmmmk", "kmmmmmk", "kmmmmmk", ".kkkkk." }     /* NET_UNKNOWN */
};

/** Colours of a state. */
static const struct {
    unsigned int screen;   /**< the screens */
    unsigned int light;    /**< the bright line */
    unsigned int mark;     /**< the mark */
} colours[NET_STATES] = {
    { 0xFFB0B0B0U, 0xFFD0D0D0U, 0 },
    { 0xFF808890U, 0xFFA8B0B8U, 0xFFD82020U },
    { 0xFF3C78D8U, 0xFF9CC4FFU, 0xFF30B040U },
    { 0xFF3C78D8U, 0xFF9CC4FFU, 0xFFF0C020U }
};

/** A larger picture: places in pixels. */
typedef struct Drawing {
    int back[4];    /**< the computer behind: left, top, width, height */
    int front[4];   /**< the one in front */
    int neck[4];    /**< its foot, the upper part */
    int foot[4];    /**< the lower part */
    int mark;       /**< width and height of the mark, in the lower right corner */
} Drawing;

/** A picture that is being drawn. */
typedef struct Picture {
    unsigned int *pixels;   /**< its pixels */
    int size;               /**< width and height */
} Picture;

/**
 * @brief Fill a box.
 * @param p The picture.
 * @param box Left, top, width and height.
 * @param inset By how much it is smaller on all sides.
 * @param colour The colour.
 */
static void fill(const Picture *p, const int *box, int inset, unsigned int colour)
{
    int x, y;

    for (y = box[1] + inset; y < box[1] + box[3] - inset; y++) {
        for (x = box[0] + inset; x < box[0] + box[2] - inset; x++) p->pixels[y * p->size + x] = colour;
    }
}

/**
 * @brief Draw a computer: outline, case, screen and a bright line on it.
 * @param p The picture.
 * @param box Its place.
 * @param state The state, for the colours.
 */
static void draw_computer(const Picture *p, const int *box, NetState state)
{
    int line[4];

    fill(p, box, 0, OUTLINE);
    fill(p, box, 1, CASE);
    fill(p, box, 2, colours[state].screen);
    line[0] = box[0] + 2;
    line[1] = box[1] + 2;
    line[2] = box[2] - 5;
    line[3] = p->size / 16;
    fill(p, line, 0, colours[state].light);
}

/**
 * @brief Draw the mark: a disc, or a cross if there is no connection.
 * @param p The picture.
 * @param n Its width and height.
 * @param state The state, not NET_NOSTACK.
 */
static void draw_mark(const Picture *p, int n, NetState state)
{
    int x, y;

    for (y = 0; y < n; y++) {
        for (x = 0; x < n; x++) {
            unsigned int *pixel = &p->pixels[(p->size - n + y) * p->size + p->size - n + x];
            int dx = 2 * x + 1 - n, dy = 2 * y + 1 - n;     /* from the centre, in half pixels */
            int d = dx * dx + dy * dy;

            if (state == NET_DOWN) {
                int a = dx - dy, b = dx + dy;
                int near = (a < 0 ? -a : a) < (b < 0 ? -b : b) ? a : b;

                if (near < 0) near = -near;
                if (near <= n / 4 + 1) *pixel = colours[state].mark;
            } else if (d <= n * n) {
                *pixel = d <= (n - 2) * (n - 2) ? colours[state].mark : OUTLINE;
            }
        }
    }
}

/**
 * @brief Draw the smallest picture.
 * @param state The state.
 * @param[out] pixels Its pixels.
 */
static void draw_small(NetState state, unsigned int *pixels)
{
    const int first = SMALL - MARK_SIZE;
    int x, y;

    for (y = 0; y < SMALL; y++) {
        for (x = 0; x < SMALL; x++) {
            char c = computers[y][x];
            char m = marks[state][0] && x >= first && y >= first ?
                     marks[state][y - first][x - first] : '.';

            if (m != '.') c = m;
            *pixels++ = c == 'k' ? OUTLINE : c == 's' ? colours[state].screen :
                        c == 'l' ? colours[state].light : c == 'm' ? colours[state].mark : 0;
        }
    }
}

void net_picture(NetState state, int size, unsigned int *pixels)
{
    static const Drawing drawings[2] = {
        { { 8, 0, 16, 12 }, { 0, 7, 16, 12 }, { 6, 19, 4, 2 }, { 3, 21, 10, 2 }, 10 },
        { { 11, 0, 21, 16 }, { 0, 9, 21, 16 }, { 8, 25, 5, 3 }, { 4, 28, 13, 3 }, 14 }
    };
    const Drawing *d = &drawings[size < 32 ? 0 : 1];
    Picture p;
    int i;

    if (size < 24) {
        draw_small(state, pixels);
        return;
    }
    p.pixels = pixels;
    p.size = size;
    for (i = 0; i < size * size; i++) pixels[i] = 0;
    draw_computer(&p, d->back, state);
    draw_computer(&p, d->front, state);
    fill(&p, d->neck, 0, OUTLINE);
    fill(&p, d->foot, 0, OUTLINE);
    if (state != NET_NOSTACK) draw_mark(&p, d->mark, state);
}
