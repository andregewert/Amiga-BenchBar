/**
 * @file appdb.h
 * @brief Interface of AppDb, the database of installed applications.
 *
 * AppDb is a commodity that reads the desktop files of the applications
 * drawer and watches it. Programs compile appdb_client.c along and use the
 * functions below; dos.library has to be open (DOSBase).
 *
 * @code
 * const AppList *apps = appdb_get(1UL << sigbit);   // NULL: AppDb is not running
 * ...
 * if (Wait(...) & (1UL << sigbit)) {                // something has changed
 *     const AppList *now = appdb_get(1UL << sigbit);
 *     if (now) { appdb_release(apps); apps = now; } // else AppDb has quit
 * }
 * ...
 * appdb_unsubscribe();
 * appdb_release(apps);
 * @endcode
 *
 * A list stays valid until it is released, even when AppDb has made a newer
 * one or has quit: it carries a counter of its users, and the last one frees
 * it. All functions have to be called from a process and wait for the answer.
 */
#ifndef APPDB_H
#define APPDB_H

#include <exec/types.h>
#include <exec/ports.h>

#include "applist.h"

/** @name Results */
/** @{ */
#define APPDB_OK          0 /**< done */
#define APPDB_NOTRUNNING  1 /**< AppDb is not running or is about to quit */
#define APPDB_NOTFOUND    2 /**< there is no such application */
#define APPDB_NOMEM       3 /**< not enough memory */
#define APPDB_FAILED      4 /**< a file could not be written */
/** @} */

/**
 * @brief Get the current list and ask to be told about changes.
 *
 * Has to be called again after each signal, for the new list; AppDb signals
 * too when it quits. Repeated calls of a task replace its subscription.
 *
 * @param signals Signal mask for changes, 0 for no subscription.
 * @return The list, to be freed with appdb_release(), or NULL.
 */
const AppList *appdb_get(ULONG signals);

/** @brief End the subscription. Every task has to do so before it ends. */
void appdb_unsubscribe(void);

/**
 * @brief Give a list back.
 * @param list The list or NULL.
 */
void appdb_release(const AppList *list);

/**
 * @brief Start an application.
 *
 * Does not wait for the start; AppDb itself reports errors to the user.
 *
 * @param id Its AppEntry.id.
 * @return An APPDB_... result.
 */
LONG appdb_launch(const char *id);

/**
 * @brief Start an application with files, e.g. for icons dropped on it.
 *
 * Started from the Workbench it gets them like icons that were selected
 * together with its own, otherwise as arguments behind those of its command.
 * Nobody can tell whether the application knows what to do with them.
 *
 * @param id Its AppEntry.id.
 * @param files Full paths of files, drawers or volumes; they are copied.
 * @param count Their number; with 0 the same as appdb_launch().
 * @return An APPDB_... result.
 */
LONG appdb_open(const char *id, const char *const *files, ULONG count);

/**
 * @brief Move an application in the quick launch area, add or remove it.
 *
 * Changes the desktop files and waits for that. The new list comes a moment
 * later, like after every change.
 *
 * @param id Its AppEntry.id.
 * @param place Its new place from 1 on, see AppEntry.quick; 0 removes it, a
 *              number that is too large makes it the last one.
 * @return An APPDB_... result.
 */
LONG appdb_quick(const char *id, ULONG place);

/**
 * @brief Read the desktop files again, for drawers without notification.
 * @return An APPDB_... result.
 */
LONG appdb_rescan(void);

/**
 * @brief End AppDb.
 * @return An APPDB_... result.
 */
LONG appdb_quit(void);

/**
 * @brief Test whether AppDb is running.
 * @return TRUE if it is.
 */
BOOL appdb_running(void);

/**
 * @brief Start AppDb from the caller's drawer or from C:.
 *
 * Returns at once; it takes a moment until appdb_get() works.
 *
 * @return FALSE if the program was not found.
 */
BOOL appdb_start(void);

/**
 * @name Protocol between client and AppDb
 * Only for appdb_client.c and AppDb itself.
 */
/** @{ */

#define APPDB_PORT "AppDb.server"   /**< name of the message port */

/** What a client wants. */
enum AppDbCommand {
    APPDB_GET,          /**< the list; subscribe if signals is not 0 */
    APPDB_UNSUBSCRIBE,  /**< end the subscription of task */
    APPDB_LAUNCH,       /**< start the application id */
    APPDB_RESCAN,       /**< read the drawer again */
    APPDB_QUIT,         /**< quit */
    APPDB_QUICK,        /**< change the quick launch area */
    APPDB_OPEN          /**< start the application id with files */
};

/** Message to AppDb. */
struct AppDbMessage {
    struct Message msg;     /**< for exec */
    LONG command;           /**< enum AppDbCommand */
    LONG result;            /**< APPDB_... */
    struct Task *task;      /**< the client */
    ULONG signals;          /**< signal mask of the subscription */
    const char *id;         /**< #APPDB_LAUNCH, #APPDB_OPEN, #APPDB_QUICK: the application */
    const AppList *list;    /**< #APPDB_GET: the answer */
    ULONG place;            /**< #APPDB_QUICK: the new place */
    const char *const *files;   /**< #APPDB_OPEN: the paths */
    ULONG nfiles;           /**< #APPDB_OPEN: their number */
};

/** Block that holds a list, from AllocVec(). */
struct AppListBlock {
    ULONG users;            /**< changed under Forbid(); the last one frees the block */
    AppList list;           /**< the list; its entries and strings follow */
};

/** The block of a list. */
#define APPLIST_BLOCK(l) \
    ((struct AppListBlock *)((char *)(l) - offsetof(struct AppListBlock, list)))

/** @} */

#endif
