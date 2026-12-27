/**
 * @file context.h
 * @brief The context menu: a single window with a few commands, or a list of windows.
 *
 * It opens after a click with the right button, on the bar or in the start menu. What it offers
 * and what a command does is up to main.c. A list too long for the screen can be
 * scrolled like the start menu.
 */
#ifndef CONTEXT_H
#define CONTEXT_H

#include <intuition/intuition.h>

#include "draw.h"

#define CONTEXT_MAX WINLIST_MAX       /**< most items of a menu */

/** @name Results of context_events() besides the number of an item */
/** @{ */
#define CONTEXT_NOTHING (-1)    /**< nothing to do */
#define CONTEXT_CANCEL  (-2)    /**< the menu shall be closed */
/** @} */

/** An item of the menu. */
typedef struct ContextItem {
    LONG text;              /**< number of its label */
    const char *label;      /**< the label itself, or NULL to use the number; it has to stay
                                 until context_close() */
    BOOL enabled;           /**< whether it can be chosen */
    int mark;               /**< #ROW_WINDOW with the state of a window, or 0; the same menu has
                                 marks for all items or for none. Or #ROW_SEPARATOR */
} ContextItem;

/**
 * @brief Open the menu.
 * @param c Pens and sizes; they are used until context_close().
 * @param bar The window of the bar.
 * @param x Wanted left edge; moved to the left if there is not enough room.
 * @param top Wanted upper edge; moved up if there is not enough room above the bar.
 * @param items The items, copied.
 * @param count Their number, up to #CONTEXT_MAX.
 * @return FALSE if the window could not be opened.
 */
BOOL context_open(Canvas *c, struct Window *bar, int x, int top, const ContextItem *items,
                  int count);

/** @brief Close the menu, if it is open. */
void context_close(void);

/**
 * @brief Test whether the menu is open.
 * @return TRUE if it is.
 */
BOOL context_is_open(void);

/**
 * @brief Test whether a window is the menu.
 * @param id The window.
 * @return TRUE if it is.
 */
BOOL context_owns(const void *id);

/**
 * @brief The signal of the menu.
 * @return The signal mask, 0 if it is closed.
 */
ULONG context_signal(void);

/**
 * @brief Handle the waiting messages.
 * @return The chosen item, #CONTEXT_NOTHING or #CONTEXT_CANCEL.
 */
int context_events(void);

/**
 * @brief Regular work.
 * @param active The active window of the system.
 * @return #CONTEXT_CANCEL when the user has activated another window, else
 *         #CONTEXT_NOTHING.
 */
int context_tick(const void *active);

#endif
