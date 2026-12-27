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
 *
 * The symbols of ARexx scripts (rexx.h) have no task: they stay until a
 * script or the user removes them, or until the bar ends.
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
 * @brief Set the order of the symbols.
 * @param order The names that come first, copied, see tray_order().
 */
void server_order(const AppletList *order);

/**
 * @brief Tell the program that its symbol was clicked, or carry out the
 *        command of a script's symbol.
 * @param i Place of the symbol.
 * @param box Where it is on the screen.
 * @return FALSE if the command could not be started.
 */
BOOL server_click(int i, const Box *box);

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

/**
 * @brief Show a symbol for a script, or change it.
 * @param name Its name.
 * @param image File of the picture, see BAR_ImageFile, or NULL to change nothing.
 * @param hint Its hint or NULL to change nothing.
 * @param command AmigaDOS command for a click, or NULL to change nothing.
 * @return enum BarResult; BAR_EXISTS if a program has a symbol with this name.
 */
LONG server_script_set(const char *name, const char *image, const char *hint, const char *command);

/**
 * @brief Remove a symbol of a script.
 * @param name Its name.
 * @return enum BarResult; BAR_EXISTS if it belongs to a program.
 */
LONG server_script_remove(const char *name);

/**
 * @brief Set the size of the symbols; tells the programs and reads files again.
 * @param size Width and height: 16, 24 or 32.
 */
void server_size(int size);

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
