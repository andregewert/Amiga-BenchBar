/**
 * @file themefile.h
 * @brief Reads the file of the theme and watches it.
 */
#ifndef THEMEFILE_H
#define THEMEFILE_H

#include <exec/types.h>

#include "theme.h"

#define THEME_DRAWER "ENVARC:BenchBar/Themes/"  /**< where themes are looked for by their name */
#define THEME_SUFFIX ".theme"                   /**< end of the names, may be left out */

/** @brief Prepare watching. */
void themefile_open(void);

/** @brief Stop watching. */
void themefile_close(void);

/**
 * @brief The signal for changes of the file.
 * @return The signal mask, 0 if no file is watched.
 */
ULONG themefile_signal(void);

/**
 * @brief Read the theme and watch its file from now on.
 *
 * The paths of its pictures are relative to the drawer of the file and are
 * completed here.
 *
 * @param name The setting: a name in #THEME_DRAWER or a path; "" for none.
 * @param[in,out] t The theme in use. Without a file it becomes the look
 *                  without a theme; if the file cannot be read now, it stays.
 * @return TRUE if it is another one now.
 */
BOOL themefile_read(const char *name, Theme *t);

#endif
