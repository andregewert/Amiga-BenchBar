/**
 * @file tip.h
 * @brief The hint: a small window with a text above the bar.
 *
 * It opens when the mouse has rested on something for a moment. Intuition
 * reports mouse movements only to the active window, which the bar usually is
 * not. So main.c looks at the mouse regularly and tells tip_tick() what is
 * under it. The hint never becomes the active window by itself.
 */
#ifndef TIP_H
#define TIP_H

#include <intuition/intuition.h>

#include "draw.h"

/**
 * @brief Tell what is under the mouse; opens, changes or closes the hint.
 * @param c Pens and sizes.
 * @param bar The window of the bar.
 * @param target Identity of the thing under the mouse, NULL for nothing.
 * @param text Its text; may change while the hint is open.
 * @param x Wanted left edge of the hint; moved if there is not enough room.
 */
void tip_tick(Canvas *c, struct Window *bar, const void *target, const char *text, int x);

/** @brief Close the hint. It opens again only for another target. */
void tip_close(void);

/**
 * @brief Test whether a window is the hint.
 * @param id The window.
 * @return TRUE if it is.
 */
BOOL tip_owns(const void *id);

#endif
