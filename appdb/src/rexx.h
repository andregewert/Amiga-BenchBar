/**
 * @file rexx.h
 * @brief ARexx port of AppDb, for scripts.
 *
 * The port is called APPDB. Commands (upper or lower case):
 * - LIST: the names of all applications in RESULT, one per line. The names
 *   are those of the desktop files without ".desktop".
 * - LIST stem: sets stem.COUNT and, from 0 on, stem.n.ID, stem.n.NAME,
 *   stem.n.COMMENT, stem.n.PROGRAM and stem.n.CATEGORIES.
 * - LAUNCH id: starts an application.
 * - RESCAN: reads the drawer again; the reply comes when this is done.
 * - QUIT: ends AppDb.
 *
 * RC is 0, 5 if there is no such application, or 10 for all other errors.
 * Programs should use the faster interface of appdb.h.
 */
#ifndef REXX_H
#define REXX_H

#include <exec/types.h>

#include "applist.h"

#define REXX_PORT "APPDB"   /**< name of the port */

/** What a script wants. */
typedef enum RexxCommand {
    REXX_NONE,      /**< no message is waiting */
    REXX_UNKNOWN,   /**< not a valid command */
    REXX_LIST,      /**< list of the applications, optionally into a stem */
    REXX_LAUNCH,    /**< start the application named by the argument */
    REXX_RESCAN,    /**< read the drawer again */
    REXX_QUIT       /**< end AppDb */
} RexxCommand;

/**
 * @brief Open the port.
 * @return FALSE if it exists already or memory is short; AppDb works without it.
 */
BOOL rexx_open(void);

/** @brief Close the port and answer all waiting messages with an error. */
void rexx_close(void);

/**
 * @brief The signal of the port.
 * @return The signal mask, 0 if it is not open.
 */
ULONG rexx_signal(void);

/**
 * @brief Take the next command. It has to be answered before the next call.
 * @param[out] arg The argument, "" if there is none; valid until the answer.
 * @return The command.
 */
RexxCommand rexx_next(const char **arg);

/**
 * @brief Answer the current command.
 * @param rc The value for RC.
 */
void rexx_reply(LONG rc);

/**
 * @brief Answer #REXX_LIST.
 * @param apps The applications.
 * @param stem The argument, "" to use RESULT.
 */
void rexx_reply_list(const AppList *apps, const char *stem);

#endif
