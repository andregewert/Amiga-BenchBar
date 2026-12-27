/**
 * @file area.h
 * @brief Let the user choose a part of the picture with the mouse.
 *
 * The picture is shown in a window without border that covers the screen, so
 * nothing changes any more under the frame that the user draws. BenchBar does
 * not come to the front while such a window is active.
 */
#ifndef AREA_H
#define AREA_H

#include <exec/types.h>
#include <graphics/gfx.h>
#include <intuition/screens.h>

#include "shots.h"

/** What area_select() has done. */
enum AreaResult {
    AREA_CHOSEN,        /**< there is an area */
    AREA_CANCELLED,     /**< Esc, right mouse button or Ctrl-C (which stays set) */
    AREA_FAILED         /**< the window cannot be opened */
};

/**
 * @brief Show the picture and wait until an area is chosen.
 * @param screen The screen, locked by the caller.
 * @param picture The picture, as large as the screen.
 * @param[out] box The area.
 * @return enum AreaResult.
 */
int area_select(struct Screen *screen, struct BitMap *picture, ShotBox *box);

#endif
