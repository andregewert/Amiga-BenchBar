/**
 * @file system.h
 * @brief Commands of the start menu for the whole system: run, restart.
 */
#ifndef SYSTEM_H
#define SYSTEM_H

#include <exec/types.h>

/**
 * @brief Open rexxsyslib.library, if it is not open yet. system_exit() closes it.
 * @return FALSE if that failed.
 */
BOOL system_rexx(void);

/**
 * @brief Carry out an AmigaDOS command without waiting for its end.
 * @param command The command. Programs need their full path, except those in C:.
 * @return FALSE if no Shell could be started; a command that does not exist
 *         is not reported.
 */
BOOL system_command(const char *command);

/**
 * @brief Open the "Execute Command" window of the Workbench.
 *
 * Workbench offers it through its ARexx port (V44): the command is
 * "MENU WINDOW ROOT INVOKE WORKBENCH.EXECUTE". Without WINDOW it is meant for
 * the active window of the Workbench, and fails with error 10 while a window
 * of another program is active. RexxMast need not run, only
 * rexxsyslib.library is needed. The reply may take until the window is
 * closed, so nobody waits for it; see system_poll().
 *
 * @return FALSE if that is not possible, e.g. because Workbench does not run.
 */
BOOL system_execute(void);

/**
 * @brief Free the replied messages of system_execute(). To be called now and then.
 * @return FALSE if Workbench reported an error.
 */
BOOL system_poll(void);

/**
 * @brief End the use of the ARexx port.
 *
 * Messages that were not replied stay in memory, with their port and the
 * library, as Workbench still uses them.
 */
void system_exit(void);

/**
 * @brief Restart the computer. Does not return.
 *
 * Asks the file systems to write their buffers before. The user has to have
 * agreed: unsaved data of other programs is lost.
 */
void system_restart(void);

/**
 * @brief The time.
 * @return Milliseconds; only differences count, the number overflows.
 */
ULONG system_milliseconds(void);

#endif
