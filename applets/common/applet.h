/**
 * @file applet.h
 * @brief What all applets have in common: start, options, symbol, menu, timer.
 *
 * An applet describes itself in a struct AppletProgram and leaves the rest to
 * applet_main(). It is compiled along with applet.c, whose texts come from the
 * catalog of the applet: messages.h needs MSG_QUIT, MSG_EXISTS and MSG_FAILED.
 *
 * Options are arguments in the Shell and tooltypes of the icon. BenchBar
 * starts its applets like from the Shell, so the tooltypes are read in every
 * case; arguments replace them.
 * - CLICK: AmigaDOS command for a click on the symbol; without it a click
 *   looks at once
 * - INTERVAL: seconds between two looks, only if AppletProgram.interval is set
 * - those in AppletProgram.options
 *
 * An applet may have items of its own in the menu (AppletProgram.menu) and wait
 * for signals of its own (AppletProgram.signals). Without CLICK a click calls
 * AppletProgram.clicked, or opens the menu if there are such items.
 *
 * If BenchBar is not running, the applet waits for it. It ends with Ctrl-C,
 * with its menu, or when its symbol is removed.
 */
#ifndef APPLET_H
#define APPLET_H

#include <exec/types.h>

#include "benchbar.h"

#define APPLET_OPTIONS 8    /**< most options of its own that an applet can have */
#define APPLET_ITEMS   7    /**< most items of its own in the menu, one less if AppletProgram.again is set */
#define APPLET_ITEM_ID 16   /**< ids of these items start here; those below belong to applet.c */

/** An applet. The functions that are not needed are NULL. */
typedef struct AppletProgram {
    const char *name;       /**< its name, that of its file and of its symbol */
    LONG again;             /**< number of the text for "look now" in the menu, -1 for none */
    LONG interval;          /**< standard value of the option INTERVAL, 0 if there is none */
    /**
     * @brief Without INTERVAL: how long to wait for the next look.
     * @return The seconds, at least 1.
     */
    LONG (*pause)(void);
    /**
     * @brief Look and describe the symbol. Only what has changed is sent.
     * @param size Width and height of the picture: 16, 24 or 32.
     * @param[out] pixels The picture, see BAR_Pixels.
     * @param[out] hint The hint, room for BAR_HINT_SIZE characters.
     */
    void (*look)(int size, ULONG *pixels, char *hint);
    /** Names of its own options, NULL at the end, or NULL; #APPLET_OPTIONS at most. */
    const char *const *options;
    /**
     * @brief Take over one of these options.
     * @param i Its number in options.
     * @param value Its value; not valid any more after the call.
     * @return FALSE if the value cannot be used.
     */
    BOOL (*option)(int i, const char *value);
    /**
     * @brief Describe its own items of the menu, or NULL. Called after look().
     *
     * They come first in the menu. The labels have to stay until the next call.
     *
     * @param[out] items Room for #APPLET_ITEMS; ids from #APPLET_ITEM_ID on.
     * @return Their number.
     */
    int (*menu)(struct BarMenuItem *items);
    /**
     * @brief One of its items was chosen. It looks again afterwards.
     * @param id The id of the item. It may be gone from the menu by now.
     */
    void (*chosen)(ULONG id);
    /**
     * @brief The signals at which to look at once, or NULL.
     * @return The signal mask, 0 for none; asked for before each Wait().
     */
    ULONG (*signals)(void);
    /**
     * @brief One of these signals has arrived, or NULL if it only has to look.
     * @return Whether to look now.
     */
    BOOL (*signalled)(void);
    /**
     * @brief The symbol was clicked, or NULL. It looks again afterwards.
     * @param event The click, with the place of the symbol.
     */
    void (*clicked)(const struct BarEvent *event);
    /** @brief The applet ends, or NULL. The symbol is gone, the catalog still open. */
    void (*end)(void);
} AppletProgram;

/**
 * @brief Carry out an AmigaDOS command without waiting for its end.
 * @param command The command, with the full path of the program.
 */
void applet_run(const char *command);

/**
 * @brief Run the applet; its main() consists of this.
 *
 * locale.library and the catalog are open while the functions are called.
 *
 * @param program The applet.
 * @param argc From main().
 * @param argv From main().
 * @return A DOS return code.
 */
int applet_main(const AppletProgram *program, int argc, char **argv);

#endif
