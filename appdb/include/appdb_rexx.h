/**
 * @file appdb_rexx.h
 * @brief ARexx port of AppDb: list and start the installed applications, for
 *        scripts.
 *
 * The port is called APPDB. Commands (upper or lower case):
 * - LIST: the names of all applications in RESULT, one per line. The names
 *   are those of the desktop files without ".desktop".
 * - LIST stem: sets stem.COUNT and, from 0 on, stem.n.ID, stem.n.NAME,
 *   stem.n.COMMENT, stem.n.PROGRAM, stem.n.CATEGORIES (as in the file) and
 *   stem.n.CATEGORY (the main category, see applist.h).
 * - LAUNCH id: starts an application.
 * - RESCAN: reads the drawer again; the reply comes when this is done.
 * - VERSION: the version of the interface in RESULT, #APPDB_VERSION.
 * - QUIT: ends AppDb.
 *
 * RC is 0, 5 if there is no such application, or 10 for all other errors.
 *
 * @code
 * ADDRESS APPDB
 * LIST apps.
 * DO i = 0 TO apps.COUNT - 1
 *    SAY apps.i.ID '-' apps.i.NAME
 * END
 * LAUNCH 'Clock'
 * @endcode
 *
 * Programs should use the faster interface of appdb.h.
 */
#ifndef APPDB_REXX_H
#define APPDB_REXX_H

#define APPDB_REXX_PORT "APPDB"     /**< name of the port */

#endif
