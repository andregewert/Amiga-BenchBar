/**
 * @file themepath.h
 * @brief Finds the file of a theme, for BenchBar and BenchBarPrefs.
 *
 * A theme that is given by its name is looked for in the drawer Themes beside
 * the program (the archive, or an installation in a single drawer), then in
 * #THEME_DRAWER.
 */
#ifndef THEMEPATH_H
#define THEMEPATH_H

#include "settings.h"

#define THEME_DRAWER   "ENVARC:BenchBar/Themes/"    /**< the usual drawer of the themes */
#define THEME_SUFFIX   ".theme"                     /**< end of the names, may be left out */
#define THEMEPATH_SIZE 384                          /**< room for the path of a theme */

/**
 * @brief Find the drawer of a theme.
 * @param name The setting: a name or a path; "" for the drawer where the user
 *             may choose one.
 * @param[out] drawer The drawer with ':' or '/' at the end, "" if the name is
 *                    a path. Room for #THEMEPATH_SIZE characters; the name and
 *                    #THEME_SUFFIX fit behind it.
 */
void themepath_drawer(const char *name, char *drawer);

/**
 * @brief Make the path of a theme. The file need not exist.
 * @param name The setting, not "".
 * @param[out] path The path, room for #THEMEPATH_SIZE characters.
 */
void themepath_find(const char *name, char *path);

#endif
