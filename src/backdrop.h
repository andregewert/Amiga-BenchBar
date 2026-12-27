/**
 * @file backdrop.h
 * @brief What is visible through the menus.
 *
 * Before a menu opens, the contents of the screen at its place are taken and
 * mixed with the area of the menu. The result is a picture that does not change
 * as long as the menu is open: what happens behind it is not visible.
 *
 * That is why the bar itself cannot be translucent: it is always open, and its
 * picture would soon be out of date. Hiding it for a moment to take a new one
 * was tried and given up, windows behind the bar make it unreliable.
 *
 * Needs a screen with more than 256 colours and cybergraphics.library.
 */
#ifndef BACKDROP_H
#define BACKDROP_H

#include "draw.h"

/**
 * @brief Take the contents of the screen for a window that is about to open.
 *
 * Also for opaque windows, as long as others are not: see backdrop_release().
 *
 * @param c The canvas with screen and theme.
 * @param left Left edge of the window.
 * @param top Its upper edge.
 * @param width Its width.
 * @param height Its height.
 * @param element What the window is, see draw_popup_frame().
 * @param over The area of an open window that the new one covers completely, or
 *             NULL. What is behind both is taken then.
 * @return The area for the UserData of the window, to be freed with
 *         backdrop_release(); its bitmap is NULL if the window is opaque. NULL
 *         if nothing is needed or there is no memory.
 */
Pattern *backdrop_create(Canvas *c, int left, int top, int width, int height, int element,
                         const Pattern *over);

/**
 * @brief The window was closed.
 *
 * What was behind it is kept for a moment. Programs need some time to draw
 * there again, and a menu that opens in the meantime would show the gaps. It is
 * kept longer as long as a window there still has to be drawn again.
 *
 * @param ground The area from backdrop_create() or NULL.
 */
void backdrop_release(Pattern *ground);

/** @brief Free what is not needed any more; to be called now and then. */
void backdrop_tick(void);

/** @brief Free everything; all windows are closed, the screen is still there. */
void backdrop_exit(void);

#endif
