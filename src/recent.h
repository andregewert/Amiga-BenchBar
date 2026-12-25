/**
 * @file recent.h
 * @brief List of the applications that were started last (portable).
 *
 * In a file it is a text with the AppEntry.id of one application per line,
 * the latest first.
 */
#ifndef RECENT_H
#define RECENT_H

#include "applist.h"

#define RECENT_MAX  10      /**< most applications in the list */
#define RECENT_ID   108     /**< room for an id with NUL; longer ones are left out */
#define RECENT_TEXT (RECENT_MAX * RECENT_ID + 1)    /**< room for the text with NUL */

/** The list. */
typedef struct Recent {
    int count;                          /**< number of applications */
    char id[RECENT_MAX][RECENT_ID];     /**< their ids, the latest first */
} Recent;

/**
 * @brief Put an application in front.
 * @param r The list.
 * @param id Its id; it may be in the list already.
 * @return Non-zero if the list has changed.
 */
int recent_add(Recent *r, const char *id);

/**
 * @brief Read the text of a file.
 * @param[out] r The list.
 * @param text The text, terminated with NUL.
 */
void recent_parse(Recent *r, const char *text);

/**
 * @brief Make the text of a file.
 * @param r The list.
 * @param[out] text The text, room for #RECENT_TEXT characters.
 */
void recent_write(const Recent *r, char *text);

/**
 * @brief Find the applications in a list of AppDb.
 *
 * Those that do not exist (now) or are not shown in menus are left out.
 *
 * @param r The list.
 * @param apps The applications.
 * @param[out] index Their places there, the latest first.
 * @param max Most applications wanted.
 * @return Their number.
 */
int recent_find(const Recent *r, const AppList *apps, short *index, int max);

#endif
