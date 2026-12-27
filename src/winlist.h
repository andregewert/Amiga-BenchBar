/**
 * @file winlist.h
 * @brief The windows shown on the bar, in a stable order (portable).
 *
 * The bar regularly takes a snapshot of the windows of its screen and merges
 * it into this list. Known windows keep their place, new ones are appended,
 * so a button never jumps because its window was activated or moved.
 * No Amiga headers: the module is part of the host test.
 */
#ifndef WINLIST_H
#define WINLIST_H

#define WINLIST_MAX   64    /**< most windows the bar can show */
#define WINLIST_TITLE 128   /**< size of a title buffer, with the final NUL */

#define WIN_APP_NONE    (-1)    /**< WinEntry.app: belongs to no known application */
#define WIN_APP_UNKNOWN (-2)    /**< WinEntry.app: has to be looked up */

/** One window, as found in a snapshot or kept in the list. */
typedef struct WinEntry {
    const void *id;             /**< identity (the struct Window), never dereferenced here */
    const void *layer;          /**< its layer, for the occlusion test */
    char title[WINLIST_TITLE];  /**< copy of the title */
    int hidden;                 /**< non-zero while the window is hidden */
    int ours;                   /**< non-zero if the bar hid it (unused in a snapshot) */
    int together;               /**< hidden with all others: 1 + its depth, the lowest window has
                                     the smallest number; else 0 (unused in a snapshot) */
    int urgent;                 /**< non-zero if it needs attention (unused in a snapshot) */
    int app;                    /**< its application in the list of AppDb, or WIN_APP_... */
    const void *owner;          /**< the task it belongs to, only for comparing, NULL if not known
                                     (unused in a snapshot) */
    int picture;                /**< what icons_draw() shows without an application, 0: not looked up
                                     yet; stays when the title changes (unused in a snapshot) */
} WinEntry;

/** The windows of the bar. */
typedef struct WinList {
    int count;                      /**< number of entries in use */
    WinEntry entry[WINLIST_MAX];    /**< the entries, in button order */
} WinList;

/**
 * @brief Merge a snapshot into the list.
 *
 * Windows missing from the snapshot are removed. A window that is hidden is
 * only shown if the bar hid it: programs may keep hidden windows on purpose.
 * The request to hide is carried out asynchronously, so WinEntry.ours is only
 * reset when a window was seen hidden before and is visible now.
 *
 * WinEntry.app of new windows and of windows with a new title becomes
 * #WIN_APP_UNKNOWN; the values in the snapshot are ignored.
 *
 * @param list The list to update.
 * @param snap The windows found.
 * @param count Their number.
 * @return Non-zero if the bar has to be drawn again.
 */
int winlist_update(WinList *list, const WinEntry *snap, int count);

/**
 * @brief Find a window.
 * @param list The list.
 * @param id The window's identity.
 * @return Its index or -1.
 */
int winlist_find(const WinList *list, const void *id);

/**
 * @brief The next window to be shown again of those that were hidden together.
 *
 * The lowest one comes first: when each is shown in front of all others, the
 * old order returns. The caller resets WinEntry.together.
 *
 * @param list The list.
 * @return Its index, -1 if there is none.
 */
int winlist_together(const WinList *list);

/**
 * @brief The next visible window in the order of the bar, after the last one
 *        comes the first one.
 * @param list The list.
 * @param id The window to start from; if it is not in the list, the search
 *           starts at the end of the bar.
 * @param step 1 to the right, -1 to the left.
 * @return Its index, that of @p id if there is no other, -1 if none is visible.
 */
int winlist_next(const WinList *list, const void *id, int step);

#endif
