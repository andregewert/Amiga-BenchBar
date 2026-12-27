/**
 * @file shots.h
 * @brief Names of the files and the chosen area (portable).
 */
#ifndef SHOTS_H
#define SHOTS_H

#define SHOT_NAME 32    /**< room for the name of a file */

/** A part of the screen. */
typedef struct ShotBox {
    long left;          /**< left edge */
    long top;           /**< upper edge */
    long width;         /**< width */
    long height;        /**< height */
} ShotBox;

/**
 * @brief The number in the name of a file.
 * @param name The name; upper and lower case do not matter.
 * @return The number, 0 if it is not a name from shot_name().
 */
long shot_number(const char *name);

/**
 * @brief Make the name of a file.
 * @param number Its number, from 1 on.
 * @param[out] name Room for SHOT_NAME characters.
 */
void shot_name(long number, char *name);

/**
 * @brief The area between two corners, which belong to it.
 * @param x0 Column of the first corner; those outside are moved to the edge.
 * @param y0 Its line.
 * @param x1 Column of the opposite corner.
 * @param y1 Its line.
 * @param width Width of the screen.
 * @param height Its height.
 * @param[out] box The area.
 */
void shot_box(long x0, long y0, long x1, long y1, long width, long height, ShotBox *box);

#endif
