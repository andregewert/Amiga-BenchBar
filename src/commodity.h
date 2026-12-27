/**
 * @file commodity.h
 * @brief BenchBar as a commodity: Exchange, clicks with the right button, hotkeys.
 *
 * Intuition only sends the right mouse button to the active window, and the
 * bar is hardly ever active. So a custom object of commodities.library looks
 * at the input events, takes those of the right button over the bar out of
 * the stream and reports them.
 */
#ifndef COMMODITY_H
#define COMMODITY_H

#include <exec/types.h>
#include <intuition/intuition.h>

/** What has happened. */
typedef enum CxEvent {
    CXE_NONE,       /**< nothing more */
    CXE_RIGHT,      /**< the right button was pressed over the bar */
    CXE_MENU,       /**< the key of the start menu was pressed */
    CXE_NEXT,       /**< the key for the next window was pressed */
    CXE_PREVIOUS,   /**< the same key with Shift */
    CXE_RELEASED,   /**< a qualifier was released, see commodity_hold() */
    CXE_SHIFT_RIGHT,    /**< like #CXE_RIGHT, with Shift held down */
    CXE_QUIT        /**< Exchange ends the program */
} CxEvent;

/**
 * @brief Register the commodity. Without it only the right button and the
 *        hotkeys are missing.
 * @param name Name of the program.
 * @param title Name with version for Exchange.
 * @param description Description for Exchange.
 */
void commodity_open(const char *name, const char *title, const char *description);

/** @brief Remove the commodity. */
void commodity_close(void);

/**
 * @brief Tell where the bar is.
 * @param win The bar, or NULL while it is closed or covered by a window.
 *            Has to be called with NULL before the window is closed.
 */
void commodity_watch(const struct Window *win);

/**
 * @brief Set the keys, instead of the present ones.
 *
 * The keys are descriptions for commodities.library, "" for none. An invalid
 * one counts as none.
 *
 * @param menu The key of the start menu.
 * @param window The key for the next window. Together with Shift it is the
 *               one for the previous window, unless it has Shift itself.
 */
void commodity_hotkeys(const char *menu, const char *window);

/**
 * @brief Report with #CXE_RELEASED when a qualifier is released, or end that.
 *
 * To be switched on before commodity_held() is asked, so that nothing is missed.
 *
 * @param on Whether to report it.
 */
void commodity_hold(BOOL on);

/**
 * @brief Test whether the user still holds down the key for the next window.
 *
 * Its qualifiers count, except Shift, because that only changes the direction.
 *
 * @return TRUE if one is held down; FALSE also if the key has none.
 */
BOOL commodity_held(void);

/**
 * @brief The signals of the commodity.
 * @return The signal mask, 0 if there is none.
 */
ULONG commodity_signals(void);

/**
 * @brief Take the next event.
 * @param[out] x #CXE_RIGHT: horizontal position in the bar.
 * @param[out] y #CXE_RIGHT: vertical position in the bar.
 * @return The event.
 */
CxEvent commodity_next(int *x, int *y);

#endif
