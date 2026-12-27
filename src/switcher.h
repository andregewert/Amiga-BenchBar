/**
 * @file switcher.h
 * @brief Geometry of the window switcher: icons in rows, a title below them (portable).
 *
 * All positions are relative to the area inside the frame. The number of icons in
 * a row and the space around them follow from the room there is.
 */
#ifndef SWITCHER_H
#define SWITCHER_H

#include "layout.h"

#define SWITCH_PAD 8    /**< usual space around an icon */

/** The geometry. */
typedef struct SwitchLayout {
    int count;      /**< number of icons that have a place, perhaps less than there are windows */
    int columns;    /**< icons in a row */
    int rows;       /**< number of rows */
    int cell;       /**< width and height of the place of an icon */
    int left;       /**< left edge of the first column; the rows are centred */
    int width;      /**< width of the whole area */
    int height;     /**< its height with the title */
    Box title;      /**< place of the title */
} SwitchLayout;

/**
 * @brief Compute the geometry.
 *
 * If there are several rows, they are about equally long. With little room the
 * icons are closer together.
 *
 * @param[out] l The geometry.
 * @param count Number of windows, at least 1.
 * @param icon Width and height of an icon.
 * @param title_width Wanted width of the title.
 * @param title_height Height of the title.
 * @param max_width Largest width of the area.
 * @param max_height Largest height of the area.
 */
void switch_layout(SwitchLayout *l, int count, int icon, int title_width, int title_height, int max_width,
                   int max_height);

/**
 * @brief Place of an icon.
 * @param l The geometry.
 * @param i Its number, less than SwitchLayout.count.
 * @param[out] b The place with the space around the icon.
 */
void switch_box(const SwitchLayout *l, int i, Box *b);

/**
 * @brief Find the icon at a position.
 * @param l The geometry.
 * @param x Horizontal position.
 * @param y Vertical position.
 * @return Its number or -1.
 */
int switch_hit(const SwitchLayout *l, int x, int y);

/**
 * @brief The icon in the row above or below.
 * @param l The geometry.
 * @param i The present one.
 * @param step 1 downwards, -1 upwards.
 * @return Its number, the present one if there is none. From above a last row
 *         that is shorter, its last icon is reached.
 */
int switch_row(const SwitchLayout *l, int i, int step);

#endif
