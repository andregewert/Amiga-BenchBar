/**
 * @file scan.h
 * @brief Reads the desktop files of a drawer.
 */
#ifndef SCAN_H
#define SCAN_H

#include <exec/types.h>

#include "applist.h"

/**
 * @brief Read all desktop files of a drawer into a new list.
 *
 * Wrong files are skipped. A drawer that cannot be read gives an empty list.
 *
 * @param drawer Path of the drawer.
 * @param langs The user's languages.
 * @param nlangs Their number.
 * @param report Print what is wrong with which file to the standard output.
 * @return The list with one user, or NULL if there is not enough memory.
 */
const AppList *scan_drawer(const char *drawer, const char *const *langs, int nlangs, BOOL report);

#endif
