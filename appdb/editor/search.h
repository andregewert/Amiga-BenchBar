/**
 * @file search.h
 * @brief Window that searches drawers for known programs and enters the
 *        checked ones.
 */
#ifndef SEARCH_H
#define SEARCH_H

#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/classusr.h>

/**
 * @brief Let the user choose a drawer and enter the programs found in it.
 *
 * Returns when the window is closed. Meanwhile the main window is busy.
 *
 * @param parent The object of the main window, which is open.
 * @param win Its window.
 * @param[out] file Name of the last desktop file that was made, DESKPROG_FILE bytes.
 * @return TRUE if files were written.
 */
BOOL search_programs(Object *parent, struct Window *win, char *file);

#endif
