/**
 * @file icons.h
 * @brief Small icons of the applications.
 *
 * Reading icons takes time, so nothing is read while drawing: icons_draw()
 * only notes that an icon is needed. The event loop then calls icons_load()
 * whenever it has nothing else to do and draws again what shows the icon.
 *
 * Applications are named by their place in the list of AppDb. Where the icon
 * comes from: the file named by Icon (an .info file or a picture for which
 * there is a datatype), else the icon of the program, else #MOTIF_WINDOW.
 *
 * The built-in motifs (motifs.h) are drawn at once, they need not be read.
 */
#ifndef ICONS_H
#define ICONS_H

#include <graphics/rastport.h>
#include <intuition/screens.h>

#include "applist.h"
#include "motifs.h"

#define ICON_SIZE MOTIF_SIZE        /**< width and height of an icon */
#define ICON_MOTIF(m) (-100 - (m))  /**< icons_draw(): a built-in motif instead of an application */

/**
 * @brief Use another screen; forgets all icons.
 *
 * Has to be called with NULL while the old screen is still open, because the
 * icons use pens of it.
 *
 * @param screen The screen or NULL.
 */
void icons_screen(struct Screen *screen);

/**
 * @brief Use another list; forgets all icons.
 * @param apps The list, which has to stay until the next call, or NULL.
 */
void icons_apps(const AppList *apps);

/** @brief Forget all icons and close the libraries. */
void icons_exit(void);

/**
 * @brief Draw an icon, or note that it has to be read.
 * @param rp Where to draw.
 * @param x Left edge.
 * @param y Upper edge.
 * @param app Place of the application in the list or #ICON_MOTIF; nothing is
 *            drawn if it is neither.
 * @param back Pen of the area behind the icon, already filled with it.
 */
void icons_draw(struct RastPort *rp, int x, int y, int app, UBYTE back);

/**
 * @brief Test whether icons have to be read.
 * @return TRUE if icons_load() has something to do.
 */
BOOL icons_waiting(void);

/**
 * @brief Read one icon that is needed.
 * @return Place of its application, which has to be drawn again, or -1 if there
 *         was nothing to read.
 */
int icons_load(void);

#endif
