/**
 * @file prefsfile.h
 * @brief Reads the settings file and watches it.
 *
 * The file in use is in ENV:, the permanent copy at the same place in
 * ENVARC:, from where the system copies it at boot time.
 */
#ifndef PREFSFILE_H
#define PREFSFILE_H

#include <exec/types.h>

#include "settings.h"

#define PREFS_DRAWER "ENV:BenchBar"                 /**< drawer of the file */
#define PREFS_FILE   PREFS_DRAWER "/BenchBar.prefs" /**< the file in use */
#define PREFS_MAX    4096                           /**< largest size of the file */

/**
 * @brief Watch the file. It need not exist; its drawer is made if necessary.
 */
void prefsfile_open(void);

/** @brief Stop watching the file. */
void prefsfile_close(void);

/**
 * @brief The signal for changes of the file.
 * @return The signal mask, 0 if it is not watched.
 */
ULONG prefsfile_signal(void);

/**
 * @brief Read the file.
 * @param[out] s The settings; the default values if there is no file.
 * @return FALSE if the file exists but cannot be read now; the settings are
 *         not changed then.
 */
BOOL prefsfile_read(Settings *s);

#endif
