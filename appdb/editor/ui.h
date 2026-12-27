/**
 * @file ui.h
 * @brief Classes, gadgets and requesters for both windows of the editor.
 */
#ifndef UI_H
#define UI_H

#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/classusr.h>

#define APPNAME "AppDbEditor"   /**< name of the program */

#define FRAME_SIDE   8      /**< space left and right inside a frame */
#define FRAME_TOPBOT 6      /**< space above and below inside a frame */
#define ROW_SPACING  4      /**< space between the rows of a group */
#define AREA_SPACING 6      /**< space between window border, frames and buttons */
#define KEY_RETURN   13     /**< character of Return */
#define KEY_ESC      27     /**< character of Esc */
#define KEY_DEL      127    /**< character of Del */

/**
 * @brief Open the libraries and classes.
 * @return FALSE if one is missing (a requester was shown).
 */
BOOL ui_open(void);

/** @brief Close what ui_open() opened. */
void ui_close(void);

/**
 * @brief Show a requester and wait for the answer.
 * @param win Its window or NULL.
 * @param text Number of the text, which may have two %s.
 * @param gadgets Number of the text of the buttons.
 * @param a The first string.
 * @param b The second string.
 * @return The answer as from EasyRequest().
 */
LONG ui_ask(struct Window *win, LONG text, LONG gadgets, const char *a, const char *b);

/**
 * @brief Tell the user about a DOS error.
 * @param win The window or NULL.
 * @param file The file.
 * @param error The error code.
 */
void ui_dos_error(struct Window *win, const char *file, LONG error);

/**
 * @brief Get an attribute of an object.
 * @param o The object.
 * @param attr The attribute.
 * @return Its value.
 */
ULONG ui_get(Object *o, ULONG attr);

/**
 * @brief Sort the categories by their translated names.
 * @param[out] order MAIN_COUNT values of enum MainCategory.
 */
void ui_categories(int *order);

/**
 * @brief Make a button as wide as its text.
 * @param id Its GA_ID.
 * @param text Number of its text.
 * @return The gadget or NULL.
 */
Object *ui_button(ULONG id, LONG text);

/**
 * @brief Make a checkbox.
 * @param id Its GA_ID.
 * @param text Number of its text.
 * @param on Whether it is checked.
 * @return The gadget or NULL.
 */
Object *ui_checkbox(ULONG id, LONG text, BOOL on);

/**
 * @brief Make a string gadget.
 * @param id Its GA_ID.
 * @param text Its contents.
 * @param size Longest contents, including NUL.
 * @return The gadget or NULL.
 */
Object *ui_string(ULONG id, const char *text, LONG size);

/**
 * @brief Make a pop-up chooser.
 * @param id Its GA_ID.
 * @param labels Its choices, with NULL at the end; have to stay.
 * @param selected The selected one.
 * @return The gadget or NULL.
 */
Object *ui_chooser(ULONG id, STRPTR *labels, LONG selected);

/**
 * @brief Make the label of a gadget.
 * @param text Number of its text.
 * @return The image or NULL.
 */
Object *ui_label(LONG text);

/**
 * @brief Make an empty group that takes the remaining room.
 * @return The group or NULL.
 */
Object *ui_filler(void);

/** Tags of the root group of a window. */
#define UI_ROOT_GROUP \
    LAYOUT_Orientation, LAYOUT_ORIENT_VERT, LAYOUT_SpaceOuter, TRUE, \
    LAYOUT_LeftSpacing, AREA_SPACING, LAYOUT_RightSpacing, AREA_SPACING, \
    LAYOUT_TopSpacing, AREA_SPACING, LAYOUT_BottomSpacing, AREA_SPACING, \
    LAYOUT_InnerSpacing, AREA_SPACING, LAYOUT_DeferLayout, TRUE

#endif
