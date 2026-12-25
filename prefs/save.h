/**
 * @file save.h
 * @brief Writes the settings file.
 */
#ifndef SAVE_H
#define SAVE_H

#include <exec/types.h>

#include "settings.h"

/**
 * @brief Write the settings.
 *
 * Comments and unknown keys of the present file are kept. BenchBar is told
 * by the file system when the file in ENV: has changed.
 *
 * @param s The settings.
 * @param permanent Write to ENVARC:, too, so that they survive a reboot.
 * @return 0 or the DOS error code.
 */
LONG save_settings(const Settings *s, BOOL permanent);

#endif
