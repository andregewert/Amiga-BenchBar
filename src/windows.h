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
 * @param[out] menus Non-zero while the active window shows its menus.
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
 * @brief Activate a window without moving it.
 * @param screen The screen.
 * @param id The window or NULL.
 */
void windows_focus(struct Screen *screen, const void *id);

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
 */
void windows_program(struct Screen *screen, const void *id, char *name, int size);

#endif
