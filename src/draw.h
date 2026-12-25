/**
 * @file draw.h
 * @brief Drawing the bar.
 *
 * Everything is drawn into an off-screen bitmap and copied to the window in
 * one go, so nothing flickers. The look is only defined in draw.c: other
 * styles (patterns, round corners) replace the functions there. The bitmap
 * has no layer, so nothing is clipped: drawing must stay inside the bar.
 */
#ifndef DRAW_H
#define DRAW_H

#include <intuition/intuition.h>
#include <intuition/screens.h>

#include "layout.h"
#include "winlist.h"

/** What is needed for drawing. */
typedef struct Canvas {
    struct Screen *screen;      /**< the screen of the bar */
    struct DrawInfo *dri;       /**< its pens and font */
    struct BitMap *bitmap;      /**< the off-screen bitmap */
    struct RastPort rp;         /**< draws into the bitmap */
    int width;                  /**< width of the bar */
    int height;                 /**< height of the bar, from the screen font */
    int start_width;            /**< width of the start button */
    int row_height;             /**< height of a menu row, room for an icon */
} Canvas;

/** What the bar shows. */
typedef struct BarState {
    WinList windows;            /**< the windows */
    const void *current;        /**< the window shown as active, or NULL */
    int pressed;                /**< button held down (see layout_hit()) */
    BOOL menu;                  /**< whether the start menu is open */
    BOOL icons;                 /**< whether the window buttons have icons */
    const char *clock;          /**< text of the clock; unused if the layout has none */
} BarState;

/**
 * @brief Prepare drawing on a screen and compute the sizes.
 * @param[out] c The canvas; draw_exit() must be called even after a failure.
 * @param screen The screen; it must stay open until draw_exit().
 * @return TRUE on success.
 */
BOOL draw_init(Canvas *c, struct Screen *screen);

/**
 * @brief Free what draw_init() allocated.
 * @param c The canvas.
 */
void draw_exit(Canvas *c);

/**
 * @brief Wanted width of a window button.
 * @param c The canvas.
 * @param chars Room for the title in characters.
 * @param icons Whether there is an icon, too.
 * @return The width.
 */
int draw_button_width(const Canvas *c, int chars, BOOL icons);

/**
 * @brief Width of the clock.
 *
 * All digits count as the widest one, so the width does not change with
 * every minute in a proportional font.
 *
 * @param c The canvas.
 * @param text Its text.
 * @return The width.
 */
int draw_clock_width(Canvas *c, const char *text);

/**
 * @brief Draw the whole bar.
 * @param c The canvas.
 * @param win The window of the bar.
 * @param l The geometry.
 * @param s What to show.
 */
void draw_bar(Canvas *c, struct Window *win, const Layout *l, const BarState *s);

#define POPUP_BORDER 2  /**< width of the frame of a menu */

#define NO_ICON (-1)    /**< draw_popup_row(): row without icon */

/** @name Flags of a menu row */
/** @{ */
#define ROW_ACTIVE   1  /**< under the mouse */
#define ROW_SUBMENU  2  /**< arrow to the right */
#define ROW_UP       4  /**< arrow for scrolling up, no label */
#define ROW_DOWN     8  /**< arrow for scrolling down, no label */
#define ROW_DISABLED 16 /**< cannot be chosen */
#define ROW_SEPARATOR 32 /**< line at the upper edge, only for rows without icon */
/** @} */

/**
 * @brief Width of a menu row.
 * @param c The canvas.
 * @param text Its label.
 * @param icon Whether it has an icon.
 * @return The width with all spaces and the arrow.
 */
int draw_popup_width(Canvas *c, const char *text, BOOL icon);

/**
 * @brief Draw the frame of a menu. Has to be the first drawing in the window.
 * @param c The canvas.
 * @param win The window of the menu.
 */
void draw_popup_frame(Canvas *c, struct Window *win);

/**
 * @brief Draw a row of a menu.
 * @param c The canvas.
 * @param win The window of the menu.
 * @param row Number of the row.
 * @param text The label.
 * @param app Application whose icon is shown, see icons_draw(), or #NO_ICON.
 * @param flags ROW_...
 */
void draw_popup_row(Canvas *c, struct Window *win, int row, const char *text, int app,
                    int flags);

#endif
