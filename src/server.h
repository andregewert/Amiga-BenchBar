/**
 * @file server.h
 * @brief The port through which other programs show symbols beside the clock
 *        and report windows that need attention.
 *
 * What the programs see is described in api/benchbar.h. The bar never waits
 * for a program and never sends it anything on its own: it only replies.
 *
 * A program that ends without bar_close() leaves a message behind whose
 * memory may belong to someone else. So the bar looks whether the task still
 * exists before it touches such a message, and removes the symbols of tasks
 * that are gone. A task that has crashed still exists for exec; the user can
 * remove its symbol.
 */
#ifndef SERVER_H
#define SERVER_H

#include <exec/types.h>

#include "tray.h"

/**
 * @brief Open the port. Without it the bar works, but has no symbols.
 * @param attention Called by server_events() when a program reports a window:
 *                  the window, only to be compared, and whether it needs
 *                  attention. Returns enum BarResult.
 */
void server_open(LONG (*attention)(const void *window, BOOL on));

/** @brief Close the port, tell the programs and forget all symbols. */
void server_close(void);

/**
 * @brief The signal of the port.
 * @return The signal mask, 0 if it is not open.
 */
ULONG server_signal(void);

/**
 * @brief Handle the waiting messages.
 * @return TRUE if the symbols have changed.
 */
BOOL server_events(void);

/**
 * @brief Remove the symbols of programs that have ended without a word.
 * @return TRUE if there were any.
 */
BOOL server_check(void);

/**
 * @brief The symbols.
 * @return The symbols; they may change with every other function of this module.
 */
const Tray *server_tray(void);

/**
 * @brief Tell the program that its symbol was clicked.
 * @param i Place of the symbol.
 * @param box Where it is on the screen.
 */
void server_click(int i, const Box *box);

/**
 * @brief Tell the program that an item of its menu was chosen.
 * @param number Number of the symbol; nothing happens if it is gone.
 * @param id Number of the item.
 */
void server_menu(ULONG number, ULONG id);

/**
 * @brief Remove a symbol because the user wants it.
 * @param i Its place.
 */
void server_remove(int i);

/** @brief Read all files again, since classic icons depend on the screen. */
void server_reload(void);

/**
 * @brief Test whether pictures have to be read.
 * @return TRUE if server_load() has something to do.
 */
BOOL server_waiting(void);

/** @brief Read one picture; needs icons_screen(). The bar has to be drawn then. */
void server_load(void);

#endif
