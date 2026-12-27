/**
 * @file switchwin.h
 * @brief The window switcher: icons of all windows in the middle of the screen.
 *
 * It only shows the windows and which of them is chosen. When it opens and
 * what happens with the chosen window is decided in main.c.
 *
 * It becomes the active window, so that Esc, Return, the cursor keys and the mouse wheel
 * reach it. The windows are those of the bar, in the same order.
 */
#ifndef SWITCHWIN_H
#define SWITCHWIN_H

#include <intuition/intuition.h>

#include "draw.h"

/** What the user has done. */
typedef enum SwitchAction {
    SWITCH_NOTHING,     /**< nothing that matters outside */
    SWITCH_CHOOSE,      /**< the chosen window shall become active */
    SWITCH_CANCEL       /**< all shall stay as it was */
} SwitchAction;

/**
 * @brief Open the switcher.
 * @param c Pens and sizes; they are used until switchwin_close().
 * @param s What the bar shows; it is used until then, too.
 * @param id The window that is chosen at first; if there is no such one, the first one.
 * @return FALSE if there is no window to show or the switcher could not be opened.
 */
BOOL switchwin_open(Canvas *c, const BarState *s, const void *id);

/** @brief Close the switcher, if it is open. */
void switchwin_close(void);

/**
 * @brief Test whether the switcher is open.
 * @return TRUE if it is.
 */
BOOL switchwin_is_open(void);

/**
 * @brief Test whether a window is the switcher.
 * @param id The window.
 * @return TRUE if it is.
 */
BOOL switchwin_owns(const void *id);

/**
 * @brief The signal of the switcher.
 * @return The signal mask, 0 if it is closed.
 */
ULONG switchwin_signal(void);

/**
 * @brief Choose another window.
 * @param step 1 for the next one, -1 for the previous one.
 */
void switchwin_step(int step);

/**
 * @brief The chosen window.
 * @return The window, NULL if there is none.
 */
const void *switchwin_chosen(void);

/**
 * @brief Draw what has changed since the last time, after the state of the bar has changed.
 *
 * Does nothing if the switcher is closed. If the number of windows is another
 * one, it opens again with another size.
 */
void switchwin_update(void);

/**
 * @brief Draw an icon that was read meanwhile.
 * @param app The application or its #ICON_PROGRAM.
 */
void switchwin_icon(int app);

/**
 * @brief Handle the waiting messages.
 * @return What the user has done.
 */
SwitchAction switchwin_events(void);

/**
 * @brief Regular work.
 * @param active The active window of the system.
 * @return FALSE if the switcher shall be closed because the user has activated
 *         another window.
 */
BOOL switchwin_tick(const void *active);

#endif
