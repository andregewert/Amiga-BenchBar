/**
 * @file grab.h
 * @brief Copy the screen and save the copy as IFF ILBM.
 *
 * The copy is made with the blitter from the bitmap of the screen, past its
 * layers. So it is there at once, contains what is really visible, and works
 * while a menu is open, too. The mouse pointer is not in the bitmap.
 *
 * Up to 256 colours the pixels are colour numbers and the palette is saved;
 * otherwise the picture has 24 bits, for which cybergraphics.library is needed.
 */
#ifndef GRAB_H
#define GRAB_H

#include <exec/types.h>
#include <graphics/gfx.h>
#include <intuition/screens.h>

#include "shots.h"

/**
 * @brief Copy a screen. An older copy is freed.
 * @param screen The screen, locked by the caller.
 * @return 0 or an error of dos.library.
 */
LONG grab_take(struct Screen *screen);

/**
 * @brief The copy.
 * @return The bitmap, as large as the screen; NULL if there is none.
 */
struct BitMap *grab_bitmap(void);

/**
 * @brief Save a part of the copy.
 *
 * The file gets the next free number. A missing drawer is created, with an
 * icon. If something fails, no incomplete file is left.
 *
 * @param box The part.
 * @param drawer The drawer.
 * @param[out] name Name of the file, room for SHOT_NAME characters.
 * @return 0 or an error of dos.library.
 */
LONG grab_save(const ShotBox *box, const char *drawer, char *name);

/**
 * @brief Open the window of the drawer on the Workbench.
 *
 * It shows all files, because the pictures have no icons. A missing drawer is
 * created as by grab_save().
 *
 * @param drawer The drawer.
 * @return 0 or an error of dos.library.
 */
LONG grab_show_drawer(const char *drawer);

/** @brief Free the copy. */
void grab_free(void);

#endif
