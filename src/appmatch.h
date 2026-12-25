/**
 * @file appmatch.h
 * @brief Finds the application a window belongs to (portable).
 */
#ifndef APPMATCH_H
#define APPMATCH_H

#include "applist.h"

/**
 * @brief Compares a title with an AmigaDOS pattern.
 * @param pattern The pattern.
 * @param title The title.
 * @return Non-zero if it matches.
 */
typedef int (*TitleMatcher)(const char *pattern, const char *title);

/**
 * @brief Find the application of a window.
 *
 * In this order: StartupWMClass is the name of the program that owns the
 * window; the file name of the program in Exec is that name (only without
 * StartupWMClass, which replaces it); X-Amiga-WindowTitle matches the title.
 * Names are compared without case.
 *
 * @param apps The applications or NULL.
 * @param task Name of the program that owns the window, "" if unknown.
 * @param title Title of the window.
 * @param match Compares titles.
 * @return Place of the application in the list or -1.
 */
int appmatch_find(const AppList *apps, const char *task, const char *title, TitleMatcher match);

/**
 * @brief The last part of an AmigaDOS path.
 * @param path The path.
 * @return Pointer into the path.
 */
const char *appmatch_file(const char *path);

#endif
