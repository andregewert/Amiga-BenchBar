/**
 * @file windows.h
 * @brief Looking at and controlling the windows of other programs.
 *
 * A window of another program may be closed at any time. The bar therefore
 * only keeps its address as an identity and checks under Forbid() that it is
 * still on the screen before each request.
 *
 * Behaviour of intuition.library 47.53 (AmigaOS 3.2.3), read in its machine
 * code: HideWindow(), ShowWindow(), WindowToFront() and ActivateWindow()
 * only queue a request, which Intuition carries out later. Their
 * result does not tell whether it worked, the next snapshot does. A hidden
 * window stays in the window list of its screen; its layers carry
 * LAYERHIDDEN. ShowWindow() accepts WINDOW_FRONTMOST.
 *
 * Closing: there is no function that presses the close gadget of a window.
 * Intuition turns the click into an input event IECLASS_CLOSEWINDOW and
 * either sends IDCMP_CLOSEWINDOW or passes the event on to console.device. An
 * IECLASS_CLOSEWINDOW event that comes from outside is only passed on, never
 * sent to an IDCMP port. So there are two ways:
 *  - Windows with IDCMP_CLOSEWINDOW get a message made by us. It has no reply
 *    port, ReplyMsg() then marks it NT_FREEMSG and windows_cleanup() frees
 *    it. If the window is closed first, ModifyIDCMP() replies the message
 *    like any other; Intuition does not free it itself.
 *  - Shell windows get the input event. console.device gives it to the
 *    window it believes to be active, whatever address it carries, so the
 *    window has to be active first.
 */
#ifndef WINDOWS_H
#define WINDOWS_H

#include <intuition/intuition.h>

#include "winlist.h"

/**
 * @brief Collect the windows that get a button.
 *
 * Left out are the bar itself, backdrop windows and windows with neither
 * title nor drag bar (menus, bubbles, splash windows).
 *
 * @param screen The screen of the bar.
 * @param bar The window of the bar.
 * @param[out] snap The windows, oldest first.
 * @param max Size of the array.
 * @param[out] active The active window of the system, may be the bar or NULL.
 * @param[out] menus Non-zero while the active window shows its menus, or while it
 *              covers the whole screen and cannot be moved (a picture, a film):
 *              the bar must not come to the front then.
 * @return Number of windows.
 */
int windows_snapshot(struct Screen *screen, struct Window *bar, WinEntry *snap, int max,
                     const void **active, int *menus);

/**
 * @brief Test whether other layers cover a layer at least partly.
 *
 * Unlike LayerOccluded(), a layer partly outside the screen does not count
 * as covered.
 *
 * @param screen The screen.
 * @param layer The layer; it need not exist any more.
 * @param ignore A layer that does not count, or NULL.
 * @return Non-zero if it is covered.
 */
int windows_covered(struct Screen *screen, const void *layer, const void *ignore);

/**
 * @brief Test whether a window is what is visible at the mouse pointer.
 * @param screen The screen.
 * @param win The window, one of ours.
 * @return FALSE if something else is there or another screen is in front.
 */
BOOL windows_under_mouse(struct Screen *screen, const struct Window *win);

/**
 * @brief Count the layers behind a layer.
 * @param screen The screen.
 * @param layer The layer; it need not exist any more.
 * @return Their number, 0 if the layer does not exist.
 */
int windows_depth(struct Screen *screen, const void *layer);

/**
 * @brief Hide a window.
 * @param screen The screen.
 * @param id The window.
 */
void windows_hide(struct Screen *screen, const void *id);

/**
 * @brief Make a hidden window visible in front of all others.
 * @param screen The screen.
 * @param id The window.
 */
void windows_show(struct Screen *screen, const void *id);

/**
 * @brief Bring a visible window to the front and activate it.
 * @param screen The screen.
 * @param id The window.
 */
void windows_activate(struct Screen *screen, const void *id);

/**
 * @brief Bring a visible window to the front without activating it.
 * @param screen The screen.
 * @param id The window.
 */
void windows_raise(struct Screen *screen, const void *id);

/**
 * @brief Activate a window without moving it.
 * @param screen The screen.
 * @param id The window or NULL.
 */
void windows_focus(struct Screen *screen, const void *id);

/** @name What can be done with a window, see windows_abilities() */
/** @{ */
#define WINDOW_CAN_ZOOM  1  /**< it has a zoom gadget */
#define WINDOW_CAN_CLOSE 2  /**< it has a close gadget that no requester blocks */
#define WINDOW_CAN_SIZE  4  /**< it has a size gadget */
/** @} */

/**
 * @brief Find out what can be done with a window.
 * @param screen The screen.
 * @param id The window.
 * @return WINDOW_CAN_..., 0 if it does not exist any more.
 */
int windows_abilities(struct Screen *screen, const void *id);

/**
 * @brief Put a window behind all others.
 * @param screen The screen.
 * @param id The window.
 */
void windows_back(struct Screen *screen, const void *id);

/**
 * @brief Switch a window between its two sizes, like its zoom gadget.
 * @param screen The screen.
 * @param id The window.
 */
void windows_zoom(struct Screen *screen, const void *id);

/** What windows_close() has done. */
typedef enum CloseResult {
    CLOSE_DONE,         /**< the program was told, or the window is gone */
    CLOSE_ACTIVATE      /**< the window has to be active, try again then */
} CloseResult;

/**
 * @brief Tell a program that the close gadget of its window was clicked.
 *
 * What happens then is up to the program, e.g. it may ask first.
 *
 * @param screen The screen.
 * @param id The window.
 * @return Whether that was possible.
 */
CloseResult windows_close(struct Screen *screen, const void *id);

/**
 * @brief Free the messages of windows_close() that were replied.
 *
 * To be called now and then. A message a program never replies is lost, also
 * after the end of the bar: the program may still use it.
 */
void windows_cleanup(void);

/**
 * @brief Name of the program a window belongs to.
 *
 * It is the task that receives the messages of the window. For a program
 * started from the Shell the name of its command is used, since its process
 * is only called "Background CLI" or the like.
 *
 * @param screen The screen.
 * @param id The window; may have been closed in the meantime.
 * @param[out] name The name without path, "" if it is unknown.
 * @param size Size of the buffer.
 * @return The task, only for comparing; it may end at any time. NULL if the
 *         window belongs to nobody. That may change: some programs,
 *         Final Writer for example, open a window without a port for messages
 *         and add it when everything in the window is set up.
 */
const void *windows_program(struct Screen *screen, const void *id, char *name, int size);

/**
 * @brief File of the program a window belongs to.
 *
 * That is its name from windows_program() in its home directory (PROGDIR:).
 * If there is no such file, because the program has started a process with
 * another name for its window, the program is looked for in this directory.
 * A process without a home directory is looked for in its current one, but not
 * in a Shell: resident commands stay unknown.
 *
 * The program may end at any time and give back the lock of that directory, so
 * DupLock() would be too late. Instead the packet for the copy is sent under
 * Forbid(), while the program still exists: the file system gets it before that
 * for freeing the lock, and keeps the order. Only its answer is waited for.
 *
 * @param screen The screen.
 * @param id The window; may have been closed in the meantime.
 * @param[out] file The full path.
 * @param size Size of the buffer.
 * @return FALSE if it is unknown.
 */
BOOL windows_program_file(struct Screen *screen, const void *id, char *file, int size);

#endif
