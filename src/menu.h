/**
 * @file menu.h
 * @brief Windows of the start menu.
 *
 * The menu has one window with the applications started last, the categories
 * and a few fixed commands, and a second one with the applications of a
 * category. Typing opens a search over all applications and the fixed commands,
 * whose first result Return starts. Intuition sends mouse moves only to the active window, also when the mouse is outside of it. So all positions are turned
 * into screen coordinates and looked up in both windows, whichever sent them.
 */
#ifndef MENU_H
#define MENU_H

#include <intuition/intuition.h>

#include "applist.h"
#include "draw.h"
#include "recent.h"

/** What the user has done in the menu. */
typedef enum MenuAction {
    MENU_NOTHING,   /**< nothing to do */
    MENU_CANCEL,    /**< the menu shall be closed */
    MENU_LAUNCH,    /**< an application was chosen, see menu_choice() */
    MENU_CONTEXT,   /**< an application was clicked with the right button, see menu_choice() */
    /* the fixed commands, in the order of their texts from MSG_MENU_RUN on */
    MENU_RUN,       /**< run a command */
    MENU_SETTINGS,  /**< open the settings */
    MENU_RESTART    /**< restart the computer */
} MenuAction;

/**
 * @brief Open the menu above the bar.
 * @param c Pens and sizes; they are used until menu_close().
 * @param bar The window of the bar.
 * @param apps The applications, which have to stay until menu_close(), or
 *             NULL if AppDb does not answer.
 * @param recent The applications to show above the categories, or NULL.
 * @param max Most of them that are shown.
 * @param icons Whether the items have icons.
 * @return FALSE if the window could not be opened.
 */
BOOL menu_open(Canvas *c, struct Window *bar, const AppList *apps, const Recent *recent, int max,
               BOOL icons);

/**
 * @brief Draw an application again after its icon has been read.
 * @param app Its place in the list.
 */
void menu_icon(int app);

/** @brief Close the menu, if it is open. */
void menu_close(void);

/**
 * @brief Test whether the menu is open.
 * @return TRUE if it is.
 */
BOOL menu_is_open(void);

/**
 * @brief Test whether a window belongs to the menu.
 * @param id The window.
 * @return TRUE if it does.
 */
BOOL menu_owns(const void *id);

/**
 * @brief The signals of the menu's windows.
 * @return The signal mask, 0 if it is closed.
 */
ULONG menu_signals(void);

/**
 * @brief Handle the waiting messages of the menu's windows.
 * @return What to do.
 */
MenuAction menu_events(void);

/**
 * @brief Handle a mouse event.
 *
 * The bar passes on its own events while the mouse button is held down on
 * the start button, so an application can be chosen by dragging, too.
 *
 * @param x Horizontal position on the screen.
 * @param y Vertical position on the screen.
 * @param released Whether the mouse button was released.
 * @return What to do.
 */
MenuAction menu_mouse(int x, int y, BOOL released);

/**
 * @brief Regular work: open the submenu under the mouse, scroll.
 *
 * Submenus open here and not with the mouse move, so that the mouse can cross
 * other categories quickly on its way to a submenu.
 *
 * @param active The active window of the system.
 * @return #MENU_CANCEL when the user has activated another window.
 */
MenuAction menu_tick(const void *active);

/**
 * @brief The application chosen last.
 * @return Its entry in the list given to menu_open().
 */
const AppEntry *menu_choice(void);

#endif
