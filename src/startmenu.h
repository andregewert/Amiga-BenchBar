/**
 * @file startmenu.h
 * @brief Content of the start menu: categories, applications, scrolling (portable).
 */
#ifndef STARTMENU_H
#define STARTMENU_H

#include "applist.h"

/** The submenus. They are the main categories of the Desktop Menu Specification. */
enum MenuCategory {
    CAT_UTILITY, CAT_DEVELOPMENT, CAT_EDUCATION, CAT_GAME, CAT_GRAPHICS, CAT_NETWORK,
    CAT_OFFICE, CAT_SCIENCE, CAT_MEDIA, CAT_SYSTEM, CAT_SETTINGS, CAT_OTHER, CAT_COUNT
};

/**
 * @brief Find the submenu of an application.
 * @param categories Its categories, e.g. "TextEditor;Utility;", or NULL.
 * @return The first known one, else #CAT_OTHER.
 */
int startmenu_category(const char *categories);

/**
 * @brief Collect the submenus that have applications.
 * @param apps The applications.
 * @param[out] cats The submenus, at most #CAT_COUNT.
 * @return Their number.
 */
int startmenu_categories(const AppList *apps, int *cats);

/**
 * @brief Collect the applications of a submenu.
 * @param apps The applications.
 * @param category The submenu.
 * @param[out] index Their places in the list.
 * @param max Size of the array.
 * @return Their number.
 */
int startmenu_apps(const AppList *apps, int category, short *index, int max);

/**
 * @brief Collect the applications for the quick launch area, in its order.
 * @param apps The applications.
 * @param[out] index Their places in the list.
 * @param max Size of the array.
 * @return Their number.
 */
int startmenu_quick(const AppList *apps, short *index, int max);

/**
 * @brief Test whether a name starts with a typed letter.
 * @param name The name.
 * @param letter The letter; case and accents do not matter.
 * @return Non-zero if it does.
 */
int startmenu_starts(const char *name, int letter);

/** @name Results of menuview_item() that are no items */
/** @{ */
#define ITEM_NONE (-1)  /**< nothing */
#define ITEM_UP   (-2)  /**< the arrow at the top */
#define ITEM_DOWN (-3)  /**< the arrow at the bottom */
/** @} */

/**
 * The part of a menu that is visible. If not all items fit, the first and
 * the last row are arrows for scrolling.
 */
typedef struct MenuView {
    int count;  /**< number of items */
    int rows;   /**< number of rows, with the arrows */
    int top;    /**< first visible item */
} MenuView;

/**
 * @brief Start at the first item.
 * @param[out] v The view.
 * @param count Number of items.
 * @param max_rows Most rows that fit on the screen, at least 3.
 */
void menuview_init(MenuView *v, int count, int max_rows);

/**
 * @brief Find out what a row shows.
 * @param v The view.
 * @param row The row.
 * @return The item, #ITEM_UP, #ITEM_DOWN or #ITEM_NONE.
 */
int menuview_item(const MenuView *v, int row);

/**
 * @brief Scroll by one item.
 * @param v The view.
 * @param arrow #ITEM_UP or #ITEM_DOWN.
 * @return Non-zero if the view has changed.
 */
int menuview_scroll(MenuView *v, int arrow);

/**
 * @brief Scroll until an item is visible.
 * @param v The view.
 * @param item The item.
 * @return Non-zero if the view has changed.
 */
int menuview_show(MenuView *v, int item);

#endif
