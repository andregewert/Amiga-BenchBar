/**
 * @file tip.c
 * @brief The hint: a small window with a text above the bar.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>

#include <proto/intuition.h>

#include <string.h>

#include "popup.h"
#include "tip.h"

#define REST_MS 600     /**< how long the mouse has to rest */
#define SHOW_MS 10000   /**< how long the hint stays open */

static struct Window *win;          /**< the window or NULL */
static const void *current;         /**< what is under the mouse */
static BOOL done;                   /**< the hint for it was shown or is not wanted */
static ULONG since;                 /**< when the mouse came there, or the hint opened (ms) */
static int mouse_x;                 /**< position of the mouse at the last look */
static int mouse_y;                 /**< position of the mouse at the last look */
static char shown[WINLIST_TITLE];   /**< text of the hint */

/**
 * @brief The time.
 * @return Milliseconds; only differences count, the number overflows.
 */
static ULONG milliseconds(void)
{
    ULONG seconds, micros;

    CurrentTime(&seconds, &micros);
    return seconds * 1000 + micros / 1000;
}

/** @brief Close the window. */
static void close_window(void)
{
    if (win) CloseWindow(win);
    win = NULL;
}

/**
 * @brief Open the window with a text, instead of an open one.
 * @param c Pens and sizes.
 * @param bar The window of the bar.
 * @param text The text.
 * @param x Wanted left edge.
 */
static void show(Canvas *c, struct Window *bar, const char *text, int x)
{
    int width;

    close_window();
    shown[0] = 0;
    strncat(shown, text, sizeof shown - 1);
    width = draw_tip_width(c, shown);
    if (width > c->screen->Width) width = c->screen->Width;
    if (x > c->screen->Width - width) x = c->screen->Width - width;
    win = popup_open(c, x, bar->TopEdge - c->row_height - 2 * POPUP_BORDER, width, 1, FALSE);
    if (win) draw_tip(c, win, shown);
}

void tip_tick(Canvas *c, struct Window *bar, const void *target, const char *text, int x)
{
    ULONG now = milliseconds();
    BOOL moved = c->screen->MouseX != mouse_x || c->screen->MouseY != mouse_y;

    mouse_x = c->screen->MouseX;
    mouse_y = c->screen->MouseY;
    if (target != current) {
        BOOL open = win != NULL;

        current = target;
        done = FALSE;
        since = now;
        close_window();
        /* from one button to the next: no need to rest again */
        if (!open || !target || !*text) return;
    } else if (win) {
        if (now - since >= SHOW_MS) close_window();
        else if (strncmp(shown, text, sizeof shown - 1)) show(c, bar, text, x);
        return;
    } else if (done || !target || !*text) {
        return;
    } else if (moved) {
        since = now;
        return;
    } else if (now - since < REST_MS) {
        return;
    }
    show(c, bar, text, x);
    done = TRUE;
    since = now;
}

void tip_close(void)
{
    close_window();
    done = TRUE;
}

BOOL tip_owns(const void *id)
{
    return id && id == win;
}
