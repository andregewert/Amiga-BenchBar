/**
 * @file lookup.h
 * @brief Finds applications by name and category (portable).
 */
#ifndef LOOKUP_H
#define LOOKUP_H

#include "applist.h"

/**
 * @brief Find an application, without regard to case.
 *
 * The names of the desktop files come first, as they are unique; only if none
 * fits, the names in the user's language are compared.
 *
 * @param list The list.
 * @param name What the user has typed.
 * @return The application or NULL.
 */
const AppEntry *lookup_name(const AppList *list, const char *name);

/**
 * @brief Test whether an application belongs to a category.
 * @param app The application.
 * @param category Name of the category as in the desktop files, without regard
 *                 to case.
 * @return Non-zero if it does.
 */
int lookup_category(const AppEntry *app, const char *category);

#endif
