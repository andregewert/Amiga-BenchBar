/**
 * @file switcher.c
 * @brief Geometry of the window switcher: icons in rows, a title below them (portable).
 */
#include "switcher.h"

void switch_layout(SwitchLayout *l, int count, int icon, int title_width, int title_height, int max_width,
                   int max_height)
{
    int pad = SWITCH_PAD + 1, fit, room;

    do {
        pad--;
        l->cell = icon + 2 * pad;
        fit = max_width / l->cell;
        if (fit < 1) fit = 1;
        l->rows = (count + fit - 1) / fit;
        room = (max_height - title_height) / l->cell;
    } while (pad > 1 && l->rows > room);
    if (room < 1) room = 1;
    l->count = count;
    if (l->rows > room) {
        l->rows = room;
        if (l->count > room * fit) l->count = room * fit;
    }
    l->columns = (l->count + l->rows - 1) / l->rows;
    l->width = l->columns * l->cell;
    if (title_width > max_width) title_width = max_width;
    if (l->width < title_width) l->width = title_width;
    l->left = (l->width - l->columns * l->cell) / 2;
    l->title.x = 0;
    l->title.y = l->rows * l->cell;
    l->title.w = l->width;
    l->title.h = title_height;
    l->height = l->title.y + title_height;
}

void switch_box(const SwitchLayout *l, int i, Box *b)
{
    b->x = l->left + i % l->columns * l->cell;
    b->y = i / l->columns * l->cell;
    b->w = b->h = l->cell;
}

int switch_hit(const SwitchLayout *l, int x, int y)
{
    int i;

    x -= l->left;
    if (x < 0 || y < 0 || x >= l->columns * l->cell || y >= l->rows * l->cell) return -1;
    i = y / l->cell * l->columns + x / l->cell;
    return i < l->count ? i : -1;
}

int switch_row(const SwitchLayout *l, int i, int step)
{
    int row = i / l->columns + step, to = i + step * l->columns;

    if (row < 0 || row >= l->rows) return i;
    return to < l->count ? to : l->count - 1;
}
