/**
 * @file context.c
 * @brief The context menu: a single window with a few commands.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>

#include <proto/intuition.h>

#include "context.h"
#include "locale.h"
#include "popup.h"

static Canvas *canvas;                  /**< pens and sizes */
static struct Window *win;              /**< the window or NULL */
static ContextItem item[CONTEXT_MAX];   /**< the items */
static int count;                       /**< their number */
static int hover;                       /**< highlighted item or #CONTEXT_NOTHING */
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
 * @brief Draw an item.
 * @param i The item.
 */
static void draw_item(int i)
{
    draw_popup_row(canvas, win, i, label(i), NO_ICON,
                   ROW_PLAIN | (i == hover ? ROW_ACTIVE : 0) | (item[i].enabled ? 0 : ROW_DISABLED));
}

/**
 * @brief Highlight another item.
 * @param i The item or #CONTEXT_NOTHING.
 */
static void set_hover(int i)
{
    int old = hover;

    if (i == old) return;
    hover = i;
    if (old >= 0) draw_item(old);
    if (i >= 0) draw_item(i);
}

BOOL context_open(Canvas *c, struct Window *bar, int x, int top, const ContextItem *items, int n)
{
    int i, w, width = 0, highest = bar->TopEdge - n * c->row_height - 2 * c->border;

    canvas = c;
    for (i = 0; i < n; i++) {
        item[i] = items[i];
        w = draw_popup_width(c, label(i), EL_CONTEXT, FALSE);
        if (w > width) width = w;
    }
    if (width > c->screen->Width) width = c->screen->Width;
    if (x > c->screen->Width - width) x = c->screen->Width - width;
    if (top > highest) top = highest;
    count = n;
    hover = CONTEXT_NOTHING;
    ticks = 0;
    win = popup_open(c, x, top, width, n * c->row_height, TRUE, EL_CONTEXT);
    if (!win) return FALSE;
    for (i = 0; i < n; i++) draw_item(i);
    return TRUE;
}

void context_close(void)
{
    if (win) CloseWindow(win);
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
 * @return The item or #CONTEXT_NOTHING.
 */
static int item_at(int x, int y)
{
    x -= win->LeftEdge;
    y -= win->TopEdge + canvas->border;
    if (x < 0 || y < 0 || x >= win->Width || y >= count * canvas->row_height)
        return CONTEXT_NOTHING;
    return y / canvas->row_height;
}

/**
 * @brief Move the highlight to the next item that can be chosen.
 * @param step 1 or -1.
 */
static void move_hover(int step)
{
    int i = hover >= 0 ? hover : step > 0 ? -1 : count, tries;

    for (tries = 0; tries < count; tries++) {
        i = (i + step + count) % count;
        if (item[i].enabled) {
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
            else if (code == KEY_RETURN) result = hover;
        } else {
            set_hover(item_at(x, y));
            if (class == IDCMP_MOUSEBUTTONS && (code == SELECTUP || code == MENUUP))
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
    return CONTEXT_NOTHING;
}
