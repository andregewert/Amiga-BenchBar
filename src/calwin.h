/**
 * @file calwin.h
 * @brief The window with the calendar sheet above the clock.
 *
 * It shows one month. The arrows beside its name, the cursor keys left and
 * right and the mouse wheel change the month, cursor up and down the year; a
 * click on the name or Return goes back to today. Names and the first day of
 * the week come from the user's locale (clock.h).
 */
#ifndef CALWIN_H
#define CALWIN_H

#include <intuition/intuition.h>

#include "draw.h"

/**
 * @brief Open the calendar with the present month.
 * @param c Pens and sizes; they are used until calwin_close().
 * @param bar The window of the bar.
 * @param right Wanted right edge, exclusive.
 * @return FALSE if there is no locale or the window could not be opened.
 */
BOOL calwin_open(Canvas *c, struct Window *bar, int right);

/** @brief Close the calendar, if it is open. */
void calwin_close(void);

/**
 * @brief Test whether the calendar is open.
 * @return TRUE if it is.
 */
BOOL calwin_is_open(void);

/**
 * @brief Test whether a window is the calendar.
 * @param id The window.
 * @return TRUE if it is.
 */
BOOL calwin_owns(const void *id);

/**
 * @brief The signal of the calendar.
 * @return The signal mask, 0 if it is closed.
 */
ULONG calwin_signal(void);

/**
 * @brief Handle the waiting messages.
 * @return FALSE if the calendar shall be closed.
 */
BOOL calwin_events(void);

/**
 * @brief Regular work: marks the new day after midnight.
 * @param active The active window of the system.
 * @return FALSE if the calendar shall be closed because the user has activated
 *         another window.
 */
BOOL calwin_tick(const void *active);

#endif
