/**
 * @file layout.c
 * @brief Geometry of the bar: start button, quick launch, window buttons,
 *        symbols, clock (portable).
 */
#include "layout.h"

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

int layout_compute(Layout *l, int width, int widest, int height, int margin, int spacing, int start_width,
                    int button_width, int clock_width, int tray_width, int tray, int quick, int count,
                    const unsigned char *narrow, int narrow_width)
{
    int h = height - 2 * margin - 1;  /* one more line for the bar's upper edge */
    int y = margin + 1;
    int left = margin + start_width + GROUP;
    int room = width - margin - left;
    int spare = widest - width;
    int w = button_width, small = narrow_width < w ? narrow_width : w, third, extra, i, x, wide;

    l->start.x = margin;
    l->start.y = y;
    l->start.w = start_width;
    l->start.h = h;

    if (clock_width > 0 && room + spare - clock_width - GROUP < h) clock_width = 0;
    l->clock.x = width - margin - clock_width;
    l->clock.y = y;
    l->clock.w = clock_width;
    l->clock.h = h;
    if (clock_width > 0) room -= clock_width + GROUP;

    third = room + spare > 0 ? (room + spare) / 3 : 0;
    if (tray > TRAY_MAX) tray = TRAY_MAX;
    if (tray * tray_width > third) tray = third / tray_width;
    /* the bar may still be too narrow for what the widest one has room for */
    extra = INSET + (clock_width > 0 ? 0 : INSET + GROUP);
    if (tray * tray_width + extra > room) tray = room > extra ? (room - extra) / tray_width : 0;
    l->tray_count = tray;
    l->area = l->clock;
    if (tray > 0) {
        /* without a clock the same space on both sides, and that to the buttons */
        int more = tray * tray_width + INSET + (clock_width > 0 ? 0 : INSET);

        l->area.x -= more;
        l->area.w += more;
        room -= more + (clock_width > 0 ? 0 : GROUP);
    }
    for (i = 0; i < tray; i++) {
        l->tray[i].x = l->area.x + INSET + i * tray_width;
        l->tray[i].y = y;
        l->tray[i].w = tray_width;
        l->tray[i].h = h;
    }

    /* a bit wider than high, so that an icon can move with a pressed button */
    if (quick > QUICK_MAX) quick = QUICK_MAX;
    if (quick * (h + 2) > third) quick = third / (h + 2);
    if (quick * (h + 2) + GROUP > room) quick = room > GROUP ? (room - GROUP) / (h + 2) : 0;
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

    l->squeezed = 0;
    if (count > BUTTONS_MAX) count = BUTTONS_MAX;
    for (wide = i = 0; i < count; i++) wide += !narrow || !narrow[i];
    if (count > 0 && wide * w + (count - wide) * small + (count - 1) * spacing > room) {
        l->squeezed = 1;
        extra = room - (count - 1) * spacing;       /* for all buttons together */
        if (wide > 0) w = (extra - (count - wide) * small) / wide;
        if (!wide || w < small) w = small = extra / count;
        if (w < h) {
            w = small = h;
            count = room < w ? 0 : (room + spacing) / (w + spacing);
        }
    }
    l->count = count;
    for (x = left, i = 0; i < count; i++) {
        l->button[i].x = x;
        l->button[i].y = y;
        l->button[i].w = narrow && narrow[i] ? small : w;
        l->button[i].h = h;
        x += l->button[i].w + spacing;
    }
    if (l->squeezed || room < 0) return width;
    return width - room + (count > 0 ? x - spacing - left : 0);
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
