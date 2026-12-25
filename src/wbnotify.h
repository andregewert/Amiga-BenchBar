/**
 * @file wbnotify.h
 * @brief Notifications about the Workbench screen closing and opening.
 *
 * Uses screennotify.library 1.0 by Stefan Becker (Aminet), which is optional:
 * without it the bar works, but its window keeps the Workbench screen open.
 * The license of that package does not allow to include its files, so the
 * small part of its interface needed here is declared in wbnotify.c.
 *
 * The library sends its messages from within CloseWorkBench() and
 * OpenWorkBench(), and the caller waits for the reply while a semaphore of
 * the library is locked. This leads to two rules:
 * - #WBN_CLOSE: close everything on the screen, then wbnotify_reply().
 * - #WBN_OPEN: wbnotify_reply() first, then open. LockPubScreen() may call
 *   OpenWorkBench() itself, which would wait for that semaphore for ever.
 */
#ifndef WBNOTIFY_H
#define WBNOTIFY_H

#include <exec/types.h>

/** What wbnotify_get() found. */
typedef enum WbEvent {
    WBN_NONE,   /**< no message */
    WBN_CLOSE,  /**< the screen is about to be closed */
    WBN_OPEN,   /**< the screen is open (again), or could not be closed */
    WBN_OTHER   /**< anything else, only to be replied */
} WbEvent;

/**
 * @brief Open the library and register for notifications.
 * @return TRUE on success, FALSE if the library is missing.
 */
BOOL wbnotify_init(void);

/**
 * @brief Unregister and close the library.
 *
 * May wait. The bar must already be closed: a notification that arrives
 * meanwhile is replied by the library.
 */
void wbnotify_exit(void);

/**
 * @brief The signal of the notifications.
 * @return The signal mask, 0 without the library.
 */
ULONG wbnotify_signal(void);

/**
 * @brief Take the next notification.
 * @return The event; all but #WBN_NONE need a wbnotify_reply().
 */
WbEvent wbnotify_get(void);

/** @brief Reply the notification taken last. */
void wbnotify_reply(void);

#endif
