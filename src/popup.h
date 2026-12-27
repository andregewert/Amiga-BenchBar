/**
 * @file popup.h
 * @brief What the windows of the menus and the calendar share.
 */
#ifndef POPUP_H
#define POPUP_H

#include <intuition/intuition.h>

#include "draw.h"

#define POPUP_ACTIVATE_TICKS 10 /**< how long a menu may take to become active */

/** @name Raw key codes */
/** @{ */
#define KEY_BACKSPACE 0x41  /**< Backspace */
#define KEY_ENTER  0x43     /**< Enter of the numeric keypad */
#define KEY_RETURN 0x44     /**< Return */
#define KEY_ESC    0x45     /**< Esc */
#define KEY_DEL    0x46     /**< Del */
#define KEY_UP     0x4C     /**< cursor up */
#define KEY_DOWN   0x4D     /**< cursor down */
#define KEY_RIGHT  0x4E     /**< cursor right */
#define KEY_LEFT   0x4F     /**< cursor left */
#define KEY_WHEEL_UP   0x7A /**< mouse wheel up */
#define KEY_WHEEL_DOWN 0x7B /**< mouse wheel down */
/** @} */

/**
 * @brief Open an empty menu window and draw its frame.
 * @param c The canvas with the screen.
 * @param left Its left edge.
 * @param top Its upper edge.
 * @param width Its width with the frame.
 * @param height Height of all rows together, without the frame.
 * @param activate Whether it becomes the active window.
 * @param element What it is, see draw_popup_frame().
 * @param over An open menu window that it covers completely, or NULL; it is
 *             not visible through the new one then.
 * @return The window or NULL.
 */
struct Window *popup_open(Canvas *c, int left, int top, int width, int height, BOOL activate,
                          int element, const struct Window *over);

/**
 * @brief Close a menu window.
 * @param win The window or NULL.
 */
void popup_close(struct Window *win);

/**
 * @brief Take a message of a menu window.
 * @param win The window or NULL.
 * @param[out] class Its IDCMP class.
 * @param[out] code Its code.
 * @param[out] x Horizontal mouse position on the screen.
 * @param[out] y Vertical mouse position on the screen.
 * @return FALSE if there is none.
 */
BOOL popup_message(struct Window *win, ULONG *class, UWORD *code, int *x, int *y);

/**
 * @brief The character of the key in the last message of popup_message().
 * @return The character (ISO-8859-1), 0 if the key makes no visible one or space, or
 *         Ctrl or an Amiga key is held down.
 */
int popup_char(void);

/**
 * @brief Whether a Shift key was held down in the last message of popup_message().
 * @return TRUE if it was.
 */
BOOL popup_shift(void);

#endif
