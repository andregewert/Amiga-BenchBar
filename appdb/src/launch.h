/**
 * @file launch.h
 * @brief Starts applications.
 */
#ifndef LAUNCH_H
#define LAUNCH_H

#include <exec/types.h>

#include "applist.h"

/**
 * @brief Start an application from a process of its own.
 *
 * So AppDb can answer other programs while a slow disk is read or a
 * requester with an error waits for the user.
 *
 * With X-Amiga-Launch=Workbench, Workbench starts the program as if its icon
 * had been double-clicked (tool types, stack of the icon); arguments of Exec
 * are ignored then. With X-Amiga-Launch=Shell it is a Shell command. Without
 * the key it is started from the Workbench if it has an icon and neither
 * arguments nor Terminal=true.
 *
 * @param list The list of the application; gets one more user until the start is done.
 * @param app The application.
 * @param files Full paths of files for it, see appdb_open(); they are copied.
 * @param nfiles Their number.
 * @return FALSE if the process could not be made.
 */
BOOL launch_start(const AppList *list, const AppEntry *app, const char *const *files,
                  ULONG nfiles);

/** @brief Wait until no such process is running, before AppDb quits. */
void launch_wait(void);

#endif
