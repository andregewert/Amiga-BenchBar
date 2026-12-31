/**
 * @file finder.h
 * @brief Finds the applets that are there.
 */
#ifndef FINDER_H
#define FINDER_H

#include <exec/types.h>

#include "applets.h"

/**
 * @brief Read the drawers of the applets.
 *
 * An applet is every program file in #APPLETS_OWN and #APPLETS_DRAWER whose
 * name the setting can hold. Of two with the same name the bar starts the
 * first one, so only one is listed.
 *
 * @param[out] l The applets, sorted by name, all switched off. Those after
 *               the first #APPLET_MAX are left out.
 */
void find_applets(AppletList *l);

/**
 * @brief Find the file of an applet, that which the bar starts.
 * @param name Its name.
 * @param[out] path Its full path.
 * @param size The room for it.
 * @return FALSE if there is none, or the path is too long.
 */
BOOL applet_file(const char *name, char *path, LONG size);

#endif
