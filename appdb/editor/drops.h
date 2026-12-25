/**
 * @file drops.h
 * @brief Icons that are dropped on the windows of the editor.
 *
 * Both windows are AppWindows with a common message port. AddAppWindow() is
 * used directly: the documentation of window.class does not tell how it
 * passes on the messages. They are replied at once, because the Workbench
 * waits for that; the paths are kept in a queue. So icons that are dropped on
 * the main window while the dialog is open have their turn after it.
 *
 * Without Workbench there are just no drops.
 */
#ifndef DROPS_H
#define DROPS_H

#include <exec/types.h>
#include <intuition/intuition.h>
#include <workbench/workbench.h>

#define DROP_PATH 256   /**< longest path, with NUL */

/** The windows, for am_ID. */
enum DropWindow {
    DROP_MAIN,      /**< the main window */
    DROP_DIALOG     /**< the dialog */
};

/** What was dropped. */
enum DropKind {
    DROP_PROGRAM,   /**< an executable file */
    DROP_PROJECT,   /**< another file; the Workbench opens it with its default tool */
    DROP_OTHER      /**< a drawer, a disk, or an icon without file */
};

/** A dropped icon. */
typedef struct Drop {
    struct MinNode node;    /**< place in the queue */
    ULONG window;           /**< enum DropWindow */
    int kind;               /**< enum DropKind */
    WORD y;                 /**< row in the window */
    char path[DROP_PATH];   /**< path of the file or drawer, SYS: for the boot volume */
} Drop;

/** @brief Get ready to receive icons. */
void drops_open(void);

/** @brief Throw waiting icons away. All windows have to be removed. */
void drops_close(void);

/**
 * @brief Signal of new icons.
 * @return The mask, 0 if there will not be any.
 */
ULONG drops_signal(void);

/**
 * @brief Let a window receive icons.
 * @param win The window.
 * @param id Its enum DropWindow.
 * @return For drops_remove(), may be NULL.
 */
struct AppWindow *drops_add(struct Window *win, ULONG id);

/**
 * @brief End what drops_add() began, before the window is closed.
 * @param aw Result of drops_add().
 */
void drops_remove(struct AppWindow *aw);

/**
 * @brief Take the next icon of a window out of the queue.
 * @param id The enum DropWindow.
 * @param[out] drop The icon.
 * @return FALSE if there is none.
 */
BOOL drops_next(ULONG id, Drop *drop);

/**
 * @brief Find the picture of a dropped icon.
 * @param[in,out] drop The icon; its path becomes that of the .info file, or
 *                stays if the file has none and may be a picture itself.
 * @return FALSE if there is no picture.
 */
BOOL drops_icon(Drop *drop);

#endif
