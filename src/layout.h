/**
 * @file layout.h
 * @brief Geometry of the bar: start button, quick launch, window buttons,
 *        symbols, clock (portable).
 */
#ifndef LAYOUT_H
#define LAYOUT_H

#include "winlist.h"

#define LAYOUT_NONE  (-1)   /**< layout_hit(): no button */
#define LAYOUT_START (-2)   /**< layout_hit(): the start button */
#define LAYOUT_CLOCK (-3)   /**< layout_hit(): the clock */
#define LAYOUT_TRAY  (-4)   /**< layout_hit(): the first symbol; LAYOUT_TRAY - i is number i */

#define TRAY_MAX   16       /**< most symbols of other programs */
#define TRAY_SPACE 4        /**< space around a symbol, both sides together */
#define QUICK_MAX  16       /**< most quick launch buttons */
#define BUTTONS_MAX (WINLIST_MAX + QUICK_MAX)   /**< most window buttons, with those of #QUICK_MERGED */

/** layout_hit(): the first quick launch button; LAYOUT_QUICK - i is number i. */
#define LAYOUT_QUICK (LAYOUT_TRAY - TRAY_MAX)

/** Whether a result of layout_hit() is a symbol. */
#define LAYOUT_IS_TRAY(hit) ((hit) <= LAYOUT_TRAY && (hit) > LAYOUT_QUICK)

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
    Box area;                   /**< the area around symbols and clock, width 0: neither */
    int tray_count;             /**< number of symbols that fit */
    Box tray[TRAY_MAX];         /**< the symbols, to the left of the clock */
    int quick_count;            /**< number of quick launch buttons that fit */
    Box quick[QUICK_MAX];       /**< the quick launch buttons */
    int squeezed;               /**< non-zero if the window buttons are narrower than wanted, or some
                                     do not fit */
    int count;                  /**< number of window buttons that fit */
    Box button[BUTTONS_MAX];    /**< the window buttons */
} Layout;

/**
 * @brief Compute width and place of a bar that may be narrower than the screen.
 * @param screen Width of the screen.
 * @param percent Wanted width in percent of the screen.
 * @param position Where it is: 0 at the left edge, 1 in the middle, 2 at the
 *                 right edge (enum BarPosition).
 * @param least Smallest useful width; the screen may be narrower.
 * @param[out] left The left edge.
 * @return The width.
 */
int layout_place(int screen, int percent, int position, int least, int *left);

/**
 * @brief Compute the geometry.
 *
 * All window buttons have the same width: the wanted one, or less if there
 * is not enough room. Those that only show an icon are smaller, unless the others
 * have to become just as small. They get no narrower than they are high; windows
 * beyond that have no button. The clock is at the right end; it is left out
 * if not even one window button would fit beside it. The quick launch buttons
 * follow the start button. They and the symbols beside the clock take a third
 * of the remaining room each at most.
 *
 * For a bar as wide as its content call it with the largest width first, then
 * with the width that it returns, and the largest one as widest: the result has
 * the same buttons.
 *
 * @param[out] l The result.
 * @param width Width of the bar.
 * @param widest Width that the bar may grow to, for the limits above; the same as
 *               width if it stays as it is.
 * @param height Height of the bar.
 * @param margin Space around the buttons.
 * @param spacing Space between two window buttons.
 * @param start_width Width of the start button.
 * @param button_width Wanted width of a window button.
 * @param clock_width Width of the clock, 0 for none.
 * @param tray_width Width of a symbol with #TRAY_SPACE.
 * @param tray Wanted number of symbols.
 * @param quick Wanted number of quick launch buttons.
 * @param count Number of window buttons.
 * @param narrow For each of them whether it only shows an icon; NULL: none does.
 * @param narrow_width Wanted width of these.
 * @return The width that is really needed, at most width.
 */
int layout_compute(Layout *l, int width, int widest, int height, int margin, int spacing, int start_width,
                    int button_width, int clock_width, int tray_width, int tray, int quick, int count,
                    const unsigned char *narrow, int narrow_width);

/**
 * @brief Find the button at a position.
 * @param l The geometry.
 * @param x Horizontal position in the bar.
 * @param y Vertical position in the bar.
 * @return Index of the window button, #LAYOUT_START, #LAYOUT_CLOCK,
 *         #LAYOUT_NONE, a symbol (#LAYOUT_IS_TRAY), or #LAYOUT_QUICK and less.
 */
int layout_hit(const Layout *l, int x, int y);

#endif
