/**
 * @file talk.h
 * @brief Talks to the notification server Herald through its ARexx port.
 *
 * Nothing waits for Herald: the answers arrive with a signal. RexxMast is not
 * necessary, only rexxsyslib.library. Described in Herald-ARexx-API.md, which
 * comes with Herald; protocol level 1 is enough.
 */
#ifndef TALK_H
#define TALK_H

#include <exec/types.h>

/**
 * @brief Ask for the number of unread messages.
 *
 * Also notices whether Herald is running. While an answer is under way
 * nothing is sent.
 */
void talk_ask(void);

/**
 * @brief Get what is known at the moment.
 * @return The number of unread messages, or #BUBBLE_OFF without Herald.
 */
LONG talk_unread(void);

/**
 * @brief Open or close the notification center.
 * @param toggle TRUE: close it if it is open. FALSE: only open it.
 */
void talk_center(BOOL toggle);

/**
 * @brief The signal of the answers.
 * @return The signal mask, 0 if there is none.
 */
ULONG talk_signal(void);

/**
 * @brief Take the answers that have arrived.
 * @return TRUE if the number has changed.
 */
BOOL talk_answers(void);

/** @brief Free everything; waits a moment for answers that are under way. */
void talk_close(void);

#endif
