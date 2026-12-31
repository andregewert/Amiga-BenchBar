/**
 * @file toolwin.h
 * @brief Window for the tooltypes of an applet.
 */
#ifndef TOOLWIN_H
#define TOOLWIN_H

#include <exec/types.h>
#include <intuition/classusr.h>
#include <intuition/intuition.h>

/** Results of toolwin_edit(). */
enum ToolwinResult {
    TOOLWIN_NONE,       /**< nothing was changed */
    TOOLWIN_SAVED,      /**< the icon was written */
    TOOLWIN_NOWINDOW,   /**< the window could not be opened */
    TOOLWIN_LARGE,      /**< the icon has more or longer tooltypes than can be edited */
    TOOLWIN_NOREAD,     /**< the icon cannot be read */
    TOOLWIN_NOWRITE     /**< the icon could not be written */
};

/**
 * @brief Edit the tooltypes of a program; returns when the window is closed.
 *
 * An applet without an icon gets the standard one for tools when it is saved.
 * icon.library tells the Workbench about the change.
 *
 * @param parent The window object of the program, which is busy meanwhile.
 * @param parent_win Its window.
 * @param name The name of the applet, for the title.
 * @param path Its file, without ".info".
 * @param[out] error The DOS error code for #TOOLWIN_NOREAD and #TOOLWIN_NOWRITE.
 * @return enum ToolwinResult.
 */
LONG toolwin_edit(Object *parent, struct Window *parent_win, const char *name, const char *path, LONG *error);

#endif
