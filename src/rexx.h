/**
 * @file rexx.h
 * @brief ARexx port of the bar, for scripts.
 *
 * The commands are described in api/benchbar_rexx.h.
 */
#ifndef REXX_H
#define REXX_H

#include <exec/types.h>

/**
 * @brief Open the port. If that fails, the bar works without it.
 * @param attention Called by rexx_events() for ATTENTION: the program and
 *                  whether its windows need attention. Returns enum BarResult.
 */
void rexx_open(LONG (*attention)(const char *program, BOOL on));

/** @brief Close the port and answer all waiting messages with an error. */
void rexx_close(void);

/**
 * @brief The signal of the port.
 * @return The signal mask, 0 if it is not open.
 */
ULONG rexx_signal(void);

/**
 * @brief Carry out the waiting commands.
 * @return TRUE if the symbols have changed.
 */
BOOL rexx_events(void);

#endif
