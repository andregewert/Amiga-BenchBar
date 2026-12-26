/**
 * @file rexx.h
 * @brief ARexx port of the bar, for scripts.
 *
 * The port is called BENCHBAR. Commands (upper or lower case):
 * - SYMBOL SET name [IMAGE file] [HINT text] [COMMAND command]: shows a
 *   symbol beside the clock, or changes what is given of one. A click on it
 *   carries out the AmigaDOS command.
 * - SYMBOL REMOVE name: removes it. Only symbols of scripts can be changed
 *   and removed. They stay after the end of the script.
 * - ATTENTION program [OFF]: highlights the buttons of all windows of a
 *   program, or ends that. It is named by its desktop file without
 *   ".desktop", by its name in the start menu or by its program file.
 *
 * The arguments follow the rules of AmigaDOS: what contains spaces has to be
 * in "", in which *" is a quotation mark and ** an asterisk. Files need
 * their full path, since the bar has another current directory.
 *
 * RC is 0, 5 if there is no such symbol or window, or 10 for all other errors.
 * Programs should use the interface of api/benchbar.h.
 */
#ifndef REXX_H
#define REXX_H

#include <exec/types.h>

#define REXX_PORT "BENCHBAR"    /**< name of the port */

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
