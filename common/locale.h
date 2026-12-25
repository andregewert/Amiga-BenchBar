/**
 * @file locale.h
 * @brief Translations through locale.library, for Systembar and AppDb.
 *
 * Compiled once per program: CATALOG_NAME is its catalog, messages.h its
 * built-in English strings (generated from the .cd by catcomp.py). Without
 * locale.library or a matching catalog the built-in strings are used.
 */
#ifndef LOCALE_H
#define LOCALE_H

#include <exec/types.h>

#include "messages.h"

/** @brief Open the catalog for the user's language. */
void locale_open(void);

/** @brief Close the catalog. */
void locale_close(void);

/**
 * @brief A text in the user's language.
 * @param id Its number, MSG_...
 * @return The text, valid until locale_close().
 */
const char *S(LONG id);

/**
 * @brief The user's languages for the keys of desktop files.
 *
 * Ends with "english" at the latest, because keys without language are English.
 *
 * @param[out] langs The names, valid until locale_close().
 * @param max Size of the array.
 * @return Number of languages.
 */
int locale_languages(const char **langs, int max);

#endif
