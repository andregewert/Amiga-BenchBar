/**
 * @file drops.h
 * @brief Icons of the Workbench that are dropped on the bar.
 *
 * The bar is an AppWindow with drop zones: one for each button of an application
 * (draw_targets()) and one for all other window buttons, so opening a window rarely changes
 * the zones. While an icon is dragged over such a button of an application, a hook shows it pressed, with
 * a picture that the bar has prepared.
 *
 * What was found in the code of workbench.library of AmigaOS 3.2:
 * - While icons are dragged, it holds LockLayers() for the screen and the
 *   semaphore of the drop zones. So nothing but the hook can draw, and no
 *   window can come to the front before the icon is dropped: ShowWindow()
 *   and the like only wait until then.
 * - The hook is always told that the icon leaves, also when it is dropped.
 * - RemoveAppWindow() never waits. It may be called while the screen is being
 *   closed, whoever does that.
 * - Adding and removing single zones takes that semaphore. So
 *   this is only done when they really change, and not when the bar closes.
 */
#ifndef DROPS_H
#define DROPS_H

#include <exec/types.h>
#include <intuition/intuition.h>

#include "layout.h"

/** Icons that were dropped together. */
typedef struct IconDrop {
    int x;                  /**< horizontal position in the bar */
    int y;                  /**< vertical position in the bar */
    ULONG count;            /**< number of files, at least 1 */
    const char *file[1];    /**< their full paths; more of them follow */
} IconDrop;

/** @brief Open workbench.library; without it no icons can be dropped. */
void drops_open(void);

/** @brief Free everything; drops_detach() comes before. */
void drops_exit(void);

/**
 * @brief Tell the Workbench where icons can be dropped.
 *
 * To be called after each change of the layout, and now and then: it is
 * repeated until the Workbench is there.
 *
 * @param win The window of the bar.
 * @param l The geometry of the buttons.
 * @param targets The buttons of applications, see draw_targets().
 * @param count Their number, up to #QUICK_MAX.
 */
void drops_update(struct Window *win, const Layout *l, const Box *targets, int count);

/**
 * @brief Set the pictures for the buttons of applications.
 *
 * Without them the buttons do not change while something is dragged over them.
 * They have to be taken away before their bitmaps are changed or freed.
 *
 * @param normal The whole bar, or NULL.
 * @param pressed The same with these buttons pressed; it may end behind them. NULL
 *                takes both away.
 */
void drops_pictures(struct BitMap *normal, struct BitMap *pressed);

/**
 * @brief The window will be closed; also takes the pictures away.
 * @param last Whether the program ends. Then this waits until the Workbench does
 *             not use the hook any more, which must not happen while the screen
 *             is being closed.
 */
void drops_detach(BOOL last);

/**
 * @brief The signal for dropped icons.
 * @return The signal mask, or 0.
 */
ULONG drops_signal(void);

/**
 * @brief Take the next icons that were dropped.
 * @return The icons, to be freed with FreeVec(), or NULL if there are none.
 */
IconDrop *drops_get(void);

#endif
