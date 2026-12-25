/**
 * @file layout.h
 * @brief Geometry of the bar: start button, window buttons, clock (portable).
 */
#ifndef LAYOUT_H
#define LAYOUT_H

#include "winlist.h"

#define LAYOUT_NONE  (-1)   /**< layout_hit(): no button */
#define LAYOUT_START (-2)   /**< layout_hit(): the start button */
#define LAYOUT_CLOCK (-3)   /**< layout_hit(): the clock */

/** A rectangle, right and bottom exclusive by way of width and height. */
typedef struct Box {
    int x;  /**< left edge */
    int y;  /**< top edge */
    int w;  /**< width */
    int h;  /**< height */
} Box;

/** Where everything on the bar is. */
typedef struct Layout {
    Box start;                  /**< the start button */
    Box clock;                  /**< the clock, width 0: none */
    int count;                  /**< number of window buttons that fit */
    Box button[WINLIST_MAX];    /**< the window buttons */
} Layout;

/**
 * @brief Compute the geometry.
 *
 * All window buttons have the same width: the wanted one, or less if there
 * is not enough room. They get no narrower than they are high; windows
 * beyond that have no button. The clock is at the right end; it is left out
 * if not even one window button would fit beside it.
 *
 * @param[out] l The result.
 * @param width Width of the bar.
 * @param height Height of the bar.
 * @param start_width Width of the start button.
 * @param button_width Wanted width of a window button.
 * @param clock_width Width of the clock, 0 for none.
 * @param count Number of windows.
 */
void layout_compute(Layout *l, int width, int height, int start_width, int button_width,
                    int clock_width, int count);

/**
 * @brief Find the button at a position.
 * @param l The geometry.
 * @param x Horizontal position in the bar.
 * @param y Vertical position in the bar.
 * @return Index of the window button, #LAYOUT_START, #LAYOUT_CLOCK or
 *         #LAYOUT_NONE.
 */
int layout_hit(const Layout *l, int x, int y);

#endif
