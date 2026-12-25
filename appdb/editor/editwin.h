/**
 * @file editwin.h
 * @brief Dialog for one desktop file.
 */
#ifndef EDITWIN_H
#define EDITWIN_H

#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/classusr.h>

#include "drops.h"

/**
 * @brief Let the user change a desktop file or make a new one.
 *
 * Returns when the dialog is closed. Meanwhile the main window is busy.
 *
 * @param parent The object of the main window, which is open.
 * @param win Its window.
 * @param langs The user's languages, the preferred one first.
 * @param nlangs Their number.
 * @param[in,out] file Name of the file, "" for a new one; then it gets the
 *                name of the file that was made, at least 31 bytes.
 * @param drop A dropped file that fills in a new entry, or NULL.
 * @return TRUE if a file was written.
 */
BOOL edit_entry(Object *parent, struct Window *win, const char *const *langs, int nlangs,
                char *file, const Drop *drop);

#endif
