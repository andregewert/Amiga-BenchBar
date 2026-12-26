/**
 * @file tint.h
 * @brief Lay a translucent colour over a picture.
 *
 * Needs a screen with more than 256 colours and cybergraphics.library.
 */
#ifndef TINT_H
#define TINT_H

#include <exec/types.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <intuition/screens.h>

#include "pattern.h"

/**
 * @brief Test whether pictures can be mixed on a screen.
 *
 * Opens cybergraphics.library if necessary; icons_exit() closes it.
 *
 * @param screen The screen.
 * @return FALSE if everything has to be opaque.
 */
BOOL tint_possible(struct Screen *screen);

/**
 * @brief Copy a part of a picture with a colour over it.
 * @param from The picture.
 * @param sx Left edge of the part.
 * @param sy Its upper edge.
 * @param to Where to draw.
 * @param x Left edge there.
 * @param y Upper edge there.
 * @param w Width.
 * @param h Height.
 * @param rgb The colour (0xRRGGBB).
 * @param percent How opaque it is, 0 to 100.
 * @return FALSE if there is no memory; nothing is drawn then.
 */
BOOL tint_copy(struct BitMap *from, int sx, int sy, struct RastPort *to, int x, int y, int w, int h,
               ULONG rgb, int percent);

/**
 * @brief Make a pattern from another one with a colour over it.
 * @param[out] p The new pattern, empty if there is no memory; to be freed with
 *               pattern_free().
 * @param from The other one, has a bitmap.
 * @param width Only that much of its width is needed.
 * @param height Only that much of its height is needed.
 * @param screen The screen.
 * @param rgb The colour (0xRRGGBB).
 * @param percent How opaque it is, 0 to 100.
 */
void tint_pattern(Pattern *p, const Pattern *from, int width, int height, struct Screen *screen,
                  ULONG rgb, int percent);

#endif
