/**
 * @file pattern.h
 * @brief A picture that fills an area as a pattern.
 *
 * Datatypes read the picture, so it may have any format for which there is a
 * datatype, and adapt it to the colours of the screen. The pens for that belong
 * to the pattern, so it has to be freed before the screen is closed.
 */
#ifndef PATTERN_H
#define PATTERN_H

#include <exec/types.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <intuition/classusr.h>
#include <intuition/screens.h>

/** A pattern; without a picture all its fields are 0. */
typedef struct Pattern {
    Object *picture;            /**< the picture, owns its pens */
    struct BitMap *bitmap;      /**< what is drawn, or NULL */
    BOOL own;                   /**< whether we have allocated the bitmap */
    int width;                  /**< its width */
    int height;                 /**< its height */
} Pattern;

/**
 * @brief Load a pattern.
 * @param[out] p The pattern; pattern_free() may be called in any case.
 * @param screen The screen.
 * @param path The file of the picture.
 * @return FALSE if it cannot be read.
 */
BOOL pattern_load(Pattern *p, struct Screen *screen, const char *path);

/**
 * @brief Free a pattern.
 * @param p The pattern.
 */
void pattern_free(Pattern *p);

/**
 * @brief Fill a box. The pattern starts at the origin of the window or bitmap.
 * @param p The pattern, has a bitmap.
 * @param rp Where to draw; nothing is drawn outside the box.
 * @param x Left edge.
 * @param y Upper edge.
 * @param w Width.
 * @param h Height.
 */
void pattern_fill(const Pattern *p, struct RastPort *rp, int x, int y, int w, int h);

#endif
