/**
 * @file layout.c
 * @brief Geometry of the bar: start button, quick launch, window buttons,
 *        symbols, clock (portable).
 */
#include "layout.h"

#define EDGE  2     /**< space around the buttons */
#define GAP   2     /**< space between two window buttons */
#define INSET 2     /**< space between the symbols and the edge of their area */
#define GROUP 6     /**< space between the window buttons and start button or clock */

int layout_place(int screen, int percent, int position, int least, int *left)
{
    int width = screen * percent / 100;

    if (width < least) width = least;
    if (width > screen) width = screen;
    *left = (screen - width) * position / 2;
    return width;
}

void layout_compute(Layout *l, int width, int height, int start_width, int button_width,
                    int clock_width, int tray, int quick, int count)
{
    int h = height - 2 * EDGE - 1;  /* one more line for the bar's upper edge */
    int y = EDGE + 1;
    int left = EDGE + start_width + GROUP;
    int room = width - EDGE - left;
    int w = button_width, third, i;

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

    third = room > 0 ? room / 3 : 0;
    if (tray > TRAY_MAX) tray = TRAY_MAX;
    if (tray * TRAY_WIDTH > third) tray = third / TRAY_WIDTH;
    l->tray_count = tray;
    l->area = l->clock;
    if (tray > 0) {
        /* without a clock the same space on both sides, and that to the buttons */
        int more = tray * TRAY_WIDTH + INSET + (clock_width > 0 ? 0 : INSET);

        l->area.x -= more;
        l->area.w += more;
        room -= more + (clock_width > 0 ? 0 : GROUP);
    }
    for (i = 0; i < tray; i++) {
        l->tray[i].x = l->area.x + INSET + i * TRAY_WIDTH;
        l->tray[i].y = y;
        l->tray[i].w = TRAY_WIDTH;
        l->tray[i].h = h;
    }

    /* a bit wider than high, so that an icon can move with a pressed button */
    if (quick > QUICK_MAX) quick = QUICK_MAX;
    if (quick * (h + 2) > third) quick = third / (h + 2);
    l->quick_count = quick;
    for (i = 0; i < quick; i++) {
        l->quick[i].x = left;
        l->quick[i].y = y;
        l->quick[i].w = h + 2;
        l->quick[i].h = h;
        left += h + 2;
        room -= h + 2;
    }
    if (quick > 0) {
        left += GROUP;
        room -= GROUP;
    }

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
    for (i = 0; i < l->tray_count; i++) {
        if (inside(&l->tray[i], x, y)) return LAYOUT_TRAY - i;
    }
    for (i = 0; i < l->quick_count; i++) {
        if (inside(&l->quick[i], x, y)) return LAYOUT_QUICK - i;
    }
    for (i = 0; i < l->count; i++) {
        if (inside(&l->button[i], x, y)) return i;
    }
    return LAYOUT_NONE;
}
