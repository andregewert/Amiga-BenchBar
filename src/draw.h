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
    int button_width;           /**< wanted width of a window button */
} Canvas;

/** What the bar shows. */
typedef struct BarState {
    WinList windows;            /**< the windows */
    const void *current;        /**< the window shown as active, or NULL */
    int pressed;                /**< button held down (see layout_hit()) */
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
 * @brief Draw the whole bar.
 * @param c The canvas.
 * @param win The window of the bar.
 * @param l The geometry.
 * @param s What to show.
 */
void draw_bar(Canvas *c, struct Window *win, const Layout *l, const BarState *s);

#endif
