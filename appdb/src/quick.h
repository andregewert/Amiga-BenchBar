/**
 * @file quick.h
 * @brief Changes the quick launch area: writes the desktop files.
 */
#ifndef QUICK_H
#define QUICK_H

#include <exec/types.h>

#include "applist.h"

/**
 * @brief Move an application in the quick launch area, add or remove it.
 *
 * Writes X-Amiga-QuickLaunch and X-Amiga-QuickLaunchPosition of all
 * applications whose place is not the one in their file. The list does not
 * change; the drawer has to be read again.
 *
 * @param drawer The drawer of the desktop files.
 * @param apps The applications.
 * @param id AppEntry.id of the application.
 * @param place Its new place from 1 on, 0 to remove it.
 * @return An APPDB_... result.
 */
LONG quick_set(const char *drawer, const AppList *apps, const char *id, ULONG place);

#endif
