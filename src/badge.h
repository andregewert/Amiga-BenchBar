/**
 * @file badge.h
 * @brief The small number on a button that stands for several windows (portable).
 *
 * The digits are built in: beside an icon with 16 dots any font would be too
 * large. The result are masks, one line of dots per row, that draw.c fills with
 * the colours of the theme element #EL_BADGE.
 */
#ifndef BADGE_H
#define BADGE_H

#include "theme.h"

#define BADGE_ROWS  16  /**< most rows */
#define BADGE_WIDTH 32  /**< most columns */

/** The dots of one colour; in each row the highest of the 32 bits is the left column. */
typedef unsigned long BadgeMask[BADGE_ROWS];

/** The picture of a number. */
typedef struct Badge {
    int width;          /**< its width */
    int height;         /**< its height */
    BadgeMask area;     /**< the area with its frame; not all of it if it is round */
    BadgeMask light;    /**< the light part of the frame, inside the area */
    BadgeMask dark;     /**< the dark part of the frame, inside the area */
    BadgeMask effect;   /**< shadow or outline of the digits, without the digits */
    BadgeMask text;     /**< the digits */
} Badge;

/**
 * @brief Make the picture of a number.
 * @param[out] b The picture.
 * @param count The number, 0 to 99; a larger one is shown as 99.
 * @param large Whether the digits have 7 rows instead of 5.
 * @param theme The theme, for frame, style, space and shape.
 */
void badge_make(Badge *b, int count, int large, const Theme *theme);

#endif
