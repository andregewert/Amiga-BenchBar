/**
 * @file notewin.h
 * @brief The window of Notes: a text editor with a scroller (ReAction).
 *
 * The classes are only open while the window is. The text is saved when the
 * window is closed, and also when another one becomes active: nobody closes
 * his windows before a reset.
 */
#ifndef NOTEWIN_H
#define NOTEWIN_H

#include <exec/types.h>

#include "notes.h"

/** @brief Read the text for notewin_text(). A failure is only reported by notewin_open(). */
void notewin_load(void);

/** @brief Free the text. */
void notewin_free(void);

/**
 * @brief The text as it was read or saved last.
 * @return The text or NULL if there is none.
 */
const char *notewin_text(void);

/**
 * @brief Open the window. The user is told if that is not possible.
 *
 * It opens where it was closed the last time, at first above the symbol. It is
 * moved so that the bar does not cover it.
 *
 * @param symbol Place of the symbol on the Workbench screen, as high as the bar.
 * @param borderless Whether it has neither title nor border. It cannot be moved
 *                   then, so it always opens above the symbol.
 */
void notewin_open(const NotesBox *symbol, BOOL borderless);

/**
 * @brief Save the text and close the window.
 * @param end Whether the program ends. Otherwise the user can also choose to
 *            leave the window open if the text cannot be saved.
 */
void notewin_close(BOOL end);

/**
 * @brief Ask whether the window is open.
 * @return TRUE if it is.
 */
BOOL notewin_is_open(void);

/**
 * @brief The signal for events of the window.
 * @return The signal mask, 0 while it is closed.
 */
ULONG notewin_signal(void);

/**
 * @brief Handle the waiting events. May close the window.
 * @return TRUE if notewin_text() may be another one now.
 */
BOOL notewin_handle(void);

#endif
