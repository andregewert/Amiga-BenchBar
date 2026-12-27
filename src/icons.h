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
 *
 * Bar and menu may show icons in different sizes. Each size is read when it is
 * needed.
 */
#ifndef ICONS_H
#define ICONS_H

#include <graphics/rastport.h>
#include <intuition/screens.h>

#include "applist.h"
#include "image.h"
#include "motifs.h"

#define ICON_SIZE MOTIF_SIZE        /**< usual width and height of an icon */
#define ICON_MAX  (2 * MOTIF_SIZE)  /**< largest width and height of an icon */
#define ICONS_OVER (-1)             /**< instead of a pen: what is behind the icon stays visible */
#define ICON_MOTIF(m) (-100 - (m))  /**< icons_draw(): a built-in motif instead of an application */

#define ICON_PROGRAMS 64            /**< most programs known by their files, not less than #WINLIST_MAX */
#define ICON_PROGRAM(n) (-1000 - (n))   /**< icons_draw(): one of these, see icons_program() */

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
 * @brief Set the sizes besides #ICON_MAX, which is always possible; forgets all icons if they are others than before.
 * @param bar Width and height in the bar, #ICON_SIZE to #ICON_MAX.
 * @param menu The same in the menu.
 */
void icons_sizes(int bar, int menu);

/**
 * @brief Use another list; forgets all icons.
 * @param apps The list, which has to stay until the next call, or NULL.
 */
void icons_apps(const AppList *apps);

/**
 * @brief Get the icon of a program that is in no list, in the size for the bar or #ICON_MAX.
 *
 * It is read by icons_load(). Until then, and if there is none, #MOTIF_WINDOW is
 * drawn instead.
 *
 * @param file The program with its full path.
 * @return Its #ICON_PROGRAM, the same one for the same file; 0 if there is no room.
 */
int icons_program(const char *file);

/**
 * @brief The file of a program.
 * @param app Its #ICON_PROGRAM.
 * @return The path, valid until icons_programs_used(); NULL if it is none.
 */
const char *icons_program_file(int app);

/**
 * @brief Forget the icons of all other programs.
 * @param used Those that are still needed; other values than #ICON_PROGRAM do no harm.
 * @param count Their number.
 */
void icons_programs_used(const int *used, int count);

/** @brief Forget all icons and close the libraries. */
void icons_exit(void);

/**
 * @brief Draw an icon, or note that it has to be read.
 * @param rp Where to draw.
 * @param x Left edge.
 * @param y Upper edge.
 * @param size Width and height, one of those of icons_sizes() or #ICON_MAX for an application.
 * @param app Place of the application in the list #ICON_MOTIF or
 *            #ICON_PROGRAM; nothing is drawn if it is none of them.
 * @param back Pen of the area behind the icon, already filled with it, or
 *             #ICONS_OVER.
 */
void icons_draw(struct RastPort *rp, int x, int y, int size, int app, int back);

/**
 * @brief Draw pixels that do not belong to an application.
 * @param rp Where to draw.
 * @param x Left edge.
 * @param y Upper edge.
 * @param size Width and height to draw.
 * @param pixels The picture; it is fitted into that size.
 * @param given Its width and height, up to #ICON_MAX.
 * @param back Pen of the area behind them, already filled with it, or
 *             #ICONS_OVER.
 */
void icons_draw_pixels(struct RastPort *rp, int x, int y, int size, const Argb *pixels, int given, int back);

/**
 * @brief Read an icon or a picture from a file at once.
 *
 * Needs the screen, see icons_screen().
 *
 * @param path The file.
 * @param[out] pixels size * size pixels.
 * @param size The wanted width and height, up to #ICON_MAX.
 * @return FALSE if it cannot be read; the pixels stay as they are then.
 */
BOOL icons_read(const char *path, Argb *pixels, int size);

/**
 * @brief Test whether icons have to be read.
 * @return TRUE if icons_load() has something to do.
 */
BOOL icons_waiting(void);

/**
 * @brief Read one icon that is needed.
 * @return Place of its application or its #ICON_PROGRAM, which has to be drawn
 *         again, or -1 if there was nothing to read.
 */
int icons_load(void);

#endif
