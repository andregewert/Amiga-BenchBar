/**
 * @file context.c
 * @brief The context menu: a single window with a few commands, or a list of windows.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>

#include <proto/intuition.h>

#include "context.h"
#include "locale.h"
#include "popup.h"
#include "startmenu.h"

static Canvas *canvas;                  /**< pens and sizes */
static struct Window *win;              /**< the window or NULL */
static ContextItem item[CONTEXT_MAX];   /**< the items */
static MenuView view;                   /**< those that are visible */
static int hover;                       /**< highlighted item, #ITEM_UP, #ITEM_DOWN or #ITEM_NONE */
static int ticks;                       /**< context_tick() calls until the menu became active */

/**
 * @brief The label of an item.
 * @param i The item.
 * @return Its text.
 */
static const char *label(int i)
{
    return item[i].label ? item[i].label : S(item[i].text);
}

/**
 * @brief Draw a row.
 * @param row The row.
 */
static void draw_row(int row)
{
    int i = menuview_item(&view, row), flags = ROW_PLAIN;

    if (i == hover) flags |= ROW_ACTIVE;
    if (i < 0) flags |= i == ITEM_UP ? ROW_UP : ROW_DOWN;
    else flags |= item[i].mark | (item[i].enabled ? 0 : ROW_DISABLED);
    draw_popup_row(canvas, win, row, i < 0 ? "" : label(i), NO_ICON, flags);
}

/** @brief Draw all rows. */
static void draw_rows(void)
{
    int row;

    for (row = 0; row < view.rows; row++) draw_row(row);
}

/**
 * @brief Highlight another item.
 * @param i The item or ITEM_...
 */
static void set_hover(int i)
{
    int old = hover, row;

    if (i == old) return;
    hover = i;
    for (row = 0; row < view.rows; row++) {
        int shown = menuview_item(&view, row);

        if (shown == old || shown == i) draw_row(row);
    }
}

BOOL context_open(Canvas *c, struct Window *bar, int x, int top, const ContextItem *items, int n)
{
    int i, w, width = 0, widest = c->screen->Width, highest;
    int rows = (bar->TopEdge - 2 * c->border) / c->row_height;

    canvas = c;
    /* titles of windows can be very long */
    if (items[0].mark & ROW_WINDOW) widest /= 2;
    for (i = 0; i < n; i++) {
        item[i] = items[i];
        w = draw_popup_width(c, label(i), EL_CONTEXT, FALSE) + (item[i].mark & ROW_WINDOW ? draw_mark_width(c) : 0);
        if (w > width) width = w;
    }
    if (width > widest) width = widest;
    if (x > c->screen->Width - width) x = c->screen->Width - width;
    menuview_init(&view, n, rows < 3 ? 3 : rows);
    highest = bar->TopEdge - view.rows * c->row_height - 2 * c->border;
    if (top > highest) top = highest;
    hover = ITEM_NONE;
    ticks = 0;
    win = popup_open(c, x, top, width, view.rows * c->row_height, TRUE, EL_CONTEXT, NULL);
    if (!win) return FALSE;
    draw_rows();
    return TRUE;
}

void context_close(void)
{
    popup_close(win);
    win = NULL;
}

BOOL context_is_open(void)
{
    return win != NULL;
}

BOOL context_owns(const void *id)
{
    return id && id == win;
}

ULONG context_signal(void)
{
    return win ? 1UL << win->UserPort->mp_SigBit : 0;
}

/**
 * @brief Find the item at a position.
 * @param x Horizontal position on the screen.
 * @param y Vertical position on the screen.
 * @return The item or ITEM_...
 */
static int item_at(int x, int y)
{
    x -= win->LeftEdge;
    y -= win->TopEdge + canvas->border;
    if (x < 0 || y < 0 || x >= win->Width) return ITEM_NONE;
    return menuview_item(&view, y / canvas->row_height);
}

/**
 * @brief Move the highlight to the next item that can be chosen.
 * @param step 1 or -1.
 */
static void move_hover(int step)
{
    int i = hover >= 0 ? hover : step > 0 ? -1 : view.count, tries;

    for (tries = 0; tries < view.count; tries++) {
        i = (i + step + view.count) % view.count;
        if (item[i].enabled) {
            if (menuview_show(&view, i)) {
                hover = i;
                draw_rows();
            }
            set_hover(i);
            return;
        }
    }
}

int context_events(void)
{
    int result = CONTEXT_NOTHING, x, y;
    ULONG class;
    UWORD code;

    while (result == CONTEXT_NOTHING && popup_message(win, &class, &code, &x, &y)) {
        if (class == IDCMP_RAWKEY) {
            if (code == KEY_ESC) result = CONTEXT_CANCEL;
            else if (code == KEY_UP) move_hover(-1);
            else if (code == KEY_DOWN) move_hover(1);
            else if (code == KEY_RETURN && hover >= 0) result = hover;
        } else {
            set_hover(item_at(x, y));
            if (class == IDCMP_MOUSEBUTTONS && (code == SELECTUP || code == MENUUP) && hover >= 0)
                result = hover;
        }
        if (result >= 0 && !item[result].enabled) result = CONTEXT_NOTHING;
    }
    return result;
}

int context_tick(const void *active)
{
    if (!win) return CONTEXT_NOTHING;
    if (active == win) ticks = POPUP_ACTIVATE_TICKS;
    else if (ticks >= POPUP_ACTIVATE_TICKS) return CONTEXT_CANCEL;
    else ticks++;
    /* while the mouse rests on an arrow */
    if ((hover == ITEM_UP || hover == ITEM_DOWN) && menuview_scroll(&view, hover)) draw_rows();
    return CONTEXT_NOTHING;
}
