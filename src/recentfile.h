/**
 * @file recentfile.h
 * @brief Keeps the list of the applications started last in a file.
 *
 * The file is only in ENVARC:, since it has to survive a restart and no
 * other program needs it. Errors are ignored without a requester: the list
 * is then lost when the bar ends.
 */
#ifndef RECENTFILE_H
#define RECENTFILE_H

#include "recent.h"

/**
 * @brief Read the file.
 * @param[out] r The list, empty if there is no file.
 */
void recentfile_read(Recent *r);

/**
 * @brief Write the file; an empty list deletes it.
 * @param r The list.
 */
void recentfile_write(const Recent *r);

#endif
