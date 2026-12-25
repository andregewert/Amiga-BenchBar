/**
 * @file layout.c
 * @brief Geometry of the bar: start button, window buttons, clock (portable).
 */
#include "layout.h"

#define EDGE  2     /**< space around the buttons */
#define GAP   2     /**< space between two window buttons */
#define GROUP 6     /**< space between the window buttons and start button or clock */

void layout_compute(Layout *l, int width, int height, int start_width, int button_width,
                    int clock_width, int count)
{
    int h = height - 2 * EDGE - 1;  /* one more line for the bar's upper edge */
    int y = EDGE + 1;
    int left = EDGE + start_width + GROUP;
    int room = width - EDGE - left;
    int w = button_width, i;

    l->start.x = EDGE;
    l->start.y = y;
    l->start.w = start_width;
    l->start.h = h;

    if (clock_width > 0 && room - clock_width - GROUP < h) clock_width = 0;
    l->clock.x = width - EDGE - clock_width;
    l->clock.y = y;
    l->clock.w = clock_width;
    l->clock.h = h;
    if (clock_width > 0) room -= clock_width + GROUP;

    if (count > WINLIST_MAX) count = WINLIST_MAX;
    if (count > 0 && count * (w + GAP) - GAP > room) {
        w = (room + GAP) / count - GAP;
        if (w < h) {
            w = h;
            count = room < w ? 0 : (room + GAP) / (w + GAP);
        }
    }
    l->count = count;
    for (i = 0; i < count; i++) {
        l->button[i].x = left + i * (w + GAP);
        l->button[i].y = y;
        l->button[i].w = w;
        l->button[i].h = h;
    }
}

/**
 * @brief Test whether a point is in a box.
 * @param b The box.
 * @param x Horizontal position.
 * @param y Vertical position.
 * @return Non-zero if it is inside.
 */
static int inside(const Box *b, int x, int y)
{
    return x >= b->x && x < b->x + b->w && y >= b->y && y < b->y + b->h;
}

int layout_hit(const Layout *l, int x, int y)
{
    int i;

    if (inside(&l->start, x, y)) return LAYOUT_START;
    if (inside(&l->clock, x, y)) return LAYOUT_CLOCK;
    for (i = 0; i < l->count; i++) {
        if (inside(&l->button[i], x, y)) return i;
    }
    return LAYOUT_NONE;
}
