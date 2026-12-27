/**
 * @file groups.h
 * @brief Windows of the same program that share a button (portable).
 *
 * The list of windows stays as it is; this only says which button stands for
 * which windows. Without grouping each window has a button of its own, so
 * the rest of the bar need not know the difference.
 *
 * Windows belong together if they have the same application in AppDb, else if
 * they have the same picture, which means the same program file, else if they
 * have the same owner. A window that nothing is known about stays alone.
 *
 * Applications for quick launch can be among the buttons (#QUICK_MERGED). They come
 * first, in their order, and keep their place whether they have windows or not. A
 * button without windows has the size 0; its first window must not be used.
 */
#ifndef GROUPS_H
#define GROUPS_H

#include "layout.h"
#include "winlist.h"

/** The buttons and their windows. */
typedef struct Groups {
    int windows;                /**< number of windows in the list */
    int count;                  /**< number of buttons */
    short of[WINLIST_MAX];      /**< button of each window */
    int fixed;                  /**< number of buttons of applications for quick launch */
    short app[BUTTONS_MAX];     /**< the application of these, -1 for all others */
    short first[BUTTONS_MAX];   /**< first window of each button */
    short size[BUTTONS_MAX];    /**< number of windows of each button */
} Groups;

/**
 * @brief Find out which windows share a button.
 *
 * After the applications for quick launch the buttons are in the order of their
 * first windows. If windows do not share a button, those of such an application are
 * side by side.
 *
 * @param[out] g The result.
 * @param list The windows.
 * @param on 0: each one has its own button.
 * @param quick Applications for quick launch, places in the list of AppDb.
 * @param quick_count Their number, up to #QUICK_MAX.
 * @param common The value of WinEntry.picture for all windows without a known
 *               program; it does not connect them.
 */
void groups_build(Groups *g, const WinList *list, int on, const short *quick, int quick_count,
                  int common);

/**
 * @brief Put the windows of each button next to each other.
 *
 * So the button stays in its place when its first window is closed, and the key
 * for the next window goes through one group after the other.
 *
 * @param g The groups, adapted to the new order.
 * @param list Their windows.
 * @return Non-zero if a window has moved.
 */
int groups_collect(Groups *g, WinList *list);

/**
 * @brief The button of a window.
 * @param g The groups.
 * @param list Their windows.
 * @param id The window's identity.
 * @return The button or -1.
 */
int groups_find(const Groups *g, const WinList *list, const void *id);

/**
 * @brief The button without windows of an application.
 * @param g The groups.
 * @param app The application, not negative.
 * @return The button or -1.
 */
int groups_empty(const Groups *g, int app);

#endif
