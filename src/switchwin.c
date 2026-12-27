/**
 * @file switchwin.c
 * @brief The window switcher: icons of all windows in the middle of the screen.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>

#include <string.h>

#include "popup.h"
#include "switcher.h"
#include "switchwin.h"

/** What is visible of a window, to draw only what has changed. */
typedef struct Drawn {
    int icon;               /**< its icon, see draw_switch_icon() */
    int flags;              /**< ROW_..., -1: has to be drawn */
} Drawn;

static Canvas *canvas;          /**< pens and sizes */
static const BarState *state;   /**< the windows */
static struct Window *win;      /**< the window or NULL */
static SwitchLayout layout;     /**< where everything is */
static Drawn drawn[WINLIST_MAX];    /**< what is visible */
static char title[WINLIST_TITLE];   /**< the visible title */
static int title_flags;         /**< its ROW_..., -1: has to be drawn */
static int windows;             /**< number of windows when it was opened */
static const void *chosen;      /**< the chosen window */
static int place;               /**< its place, stays if the window disappears */
static int ticks;               /**< switchwin_tick() calls until the window became active */

/**
 * @brief The state of a window.
 * @param e The window.
 * @return ROW_... without #ROW_ACTIVE.
 */
static int flags_of(const WinEntry *e)
{
    return (e->hidden ? ROW_HIDDEN : 0) | (e->urgent ? ROW_ALERT : 0) |
           (!e->hidden && e->id == state->current ? ROW_CURRENT : 0);
}

/** @brief Draw what has changed. */
static void show(void)
{
    const WinEntry *e = state->windows.entry;
    int i, flags;
    Box b;

    for (i = 0; i < layout.count; i++) {
        int icon = draw_window_icon(state, &e[i]);

        flags = flags_of(&e[i]) & ~ROW_CURRENT;
        if (i == place) flags |= ROW_ACTIVE;
        if (drawn[i].icon == icon && drawn[i].flags == flags) continue;
        drawn[i].icon = icon;
        drawn[i].flags = flags;
        switch_box(&layout, i, &b);
        draw_switch_icon(canvas, win, &b, icon, flags);
    }
    e += place;
    flags = flags_of(e);
    if (flags == title_flags && !strcmp(e->title, title)) return;
    title_flags = flags;
    strcpy(title, e->title);
    draw_switch_title(canvas, win, &layout.title, title, flags);
}

/** @brief Find the chosen window again, or take the one that is at its place now. */
static void find(void)
{
    int i = winlist_find(&state->windows, chosen);

    if (i >= 0) place = i;
    if (place >= state->windows.count) place = state->windows.count - 1;
    chosen = state->windows.entry[place].id;
}

/**
 * @brief Open the window for the present number of windows.
 * @return FALSE if that is not possible.
 */
static BOOL open_window(void)
{
    struct Screen *screen = canvas->screen;
    int border = canvas->border, widest = 0, i, w;

    windows = state->windows.count;
    if (!windows) return FALSE;
    find();
    for (i = 0; i < windows; i++) {
        w = draw_switch_width(canvas, state->windows.entry[i].title);
        if (w > widest) widest = w;
    }
    /* longer titles are cut, unless the icons need the room anyway */
    if (widest > screen->Width / 2) widest = screen->Width / 2;
    switch_layout(&layout, windows, SWITCH_ICON, widest, canvas->row_height, screen->Width * 3 / 4 - 2 * border,
                  screen->Height - 2 * canvas->height - 2 * border);
    w = layout.width + 2 * border;
    for (i = 0; i < WINLIST_MAX; i++) drawn[i].flags = -1;
    title_flags = -1;
    ticks = 0;
    win = popup_open(canvas, (screen->Width - w) / 2, (screen->Height - layout.height) / 2 - border, w,
                     layout.height, TRUE, EL_SWITCHER, NULL);
    if (!win) return FALSE;
    show();
    return TRUE;
}

BOOL switchwin_open(Canvas *c, const BarState *s, const void *id)
{
    switchwin_close();
    canvas = c;
    state = s;
    chosen = id;
    place = 0;
    return open_window();
}

void switchwin_close(void)
{
    popup_close(win);
    win = NULL;
}

BOOL switchwin_is_open(void)
{
    return win != NULL;
}

BOOL switchwin_owns(const void *id)
{
    return id && id == win;
}

ULONG switchwin_signal(void)
{
    return win ? 1UL << win->UserPort->mp_SigBit : 0;
}

/**
 * @brief Choose a window.
 * @param i Its place.
 */
static void choose(int i)
{
    place = i;
    chosen = state->windows.entry[i].id;
    show();
}

void switchwin_step(int step)
{
    int n = state->windows.count;

    if (win && n) choose((place + step + n) % n);
}

const void *switchwin_chosen(void)
{
    return win ? chosen : NULL;
}

void switchwin_update(void)
{
    if (!win) return;
    if (state->windows.count != windows) {
        switchwin_close();
        open_window();
        return;
    }
    find();
    show();
}

void switchwin_icon(int app)
{
    int i;

    if (!win) return;
    for (i = 0; i < layout.count; i++) {
        if (drawn[i].icon == app) drawn[i].flags = -1;
    }
    show();
}

SwitchAction switchwin_events(void)
{
    ULONG class;
    UWORD code;
    int x, y, hit;

    while (popup_message(win, &class, &code, &x, &y)) {
        if (class == IDCMP_RAWKEY) {
            switch (code) {
            case KEY_ESC: return SWITCH_CANCEL;
            case KEY_RETURN:
            case KEY_ENTER: return SWITCH_CHOOSE;
            case KEY_LEFT:
            case KEY_WHEEL_UP: switchwin_step(-1); break;
            case KEY_RIGHT:
            case KEY_WHEEL_DOWN: switchwin_step(1); break;
            case KEY_UP: if (place < layout.count) choose(switch_row(&layout, place, -1)); break;
            case KEY_DOWN: if (place < layout.count) choose(switch_row(&layout, place, 1)); break;
            }
        } else if (class == IDCMP_MOUSEBUTTONS && (code == SELECTDOWN || code == SELECTUP)) {
            hit = switch_hit(&layout, x - win->LeftEdge - canvas->border, y - win->TopEdge - canvas->border);
            if (hit < 0) continue;
            if (code == SELECTDOWN) choose(hit);
            /* only now: the window that becomes active would get the release of the button */
            else if (hit == place) return SWITCH_CHOOSE;
        }
    }
    return SWITCH_NOTHING;
}

BOOL switchwin_tick(const void *active)
{
    if (!win) return TRUE;
    if (active == win) ticks = POPUP_ACTIVATE_TICKS;
    else if (ticks >= POPUP_ACTIVATE_TICKS) return FALSE;
    else ticks++;
    return TRUE;
}
