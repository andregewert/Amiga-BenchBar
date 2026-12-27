/**
 * @file notes.h
 * @brief What Notes calculates: end of the text, place of its window (portable).
 */
#ifndef NOTES_H
#define NOTES_H

#define NOTES_BOX_TEXT 32   /**< room for the text of a place, see notes_box_write() */

/** A place on the screen. */
typedef struct NotesBox {
    long left;      /**< left edge */
    long top;       /**< upper edge */
    long width;     /**< width */
    long height;    /**< height */
} NotesBox;

/**
 * @brief The length of a text without the empty lines at its end.
 *
 * The editor may add a line end with each export. So none is given to it, and
 * the file always ends with exactly one.
 *
 * @param text The text.
 * @return The length, 0 if there are only line ends.
 */
long notes_length(const char *text);

/**
 * @brief The part of the screen beside the bar, above or below it.
 * @param symbol Place of the symbol, as high as the bar.
 * @param screen_width Width of the screen.
 * @param screen_height Its height.
 * @param[out] area The larger one of the two parts.
 */
void notes_area(const NotesBox *symbol, long screen_width, long screen_height, NotesBox *area);

/**
 * @brief Make a place fit into an area; the screen may be another one than last time.
 * @param[in,out] box The place.
 * @param area The area.
 */
void notes_fit(NotesBox *box, const NotesBox *area);

/**
 * @brief Move a place beside the bar, its right edge at that of the symbol.
 * @param[in,out] box The place; its size is only changed if it does not fit.
 * @param symbol Place of the symbol.
 * @param area The area, from notes_area().
 */
void notes_attach(NotesBox *box, const NotesBox *symbol, const NotesBox *area);

/**
 * @brief Move the edges of a place that are not at the symbol to the mouse.
 *
 * The opposite edges stay where they are.
 *
 * @param[in,out] box The place.
 * @param area The area, from notes_area().
 * @param x Horizontal position of the mouse for the left edge, or -1.
 * @param y Vertical position for the upper edge, or for the lower one if the
 *          area is below the bar; or -1.
 */
void notes_size(NotesBox *box, const NotesBox *area, long x, long y);

/**
 * @brief Count the line ends of a text.
 * @param text The text.
 * @return Their number.
 */
long notes_line_ends(const char *text);

/**
 * @brief The length of a line.
 * @param text The text.
 * @param line Number of the line, from 0 on.
 * @return Its length without the line end, 0 if there is no such line.
 */
long notes_line_length(const char *text, long line);

/**
 * @brief Read a place that notes_box_write() has written.
 * @param text The text.
 * @param[out] box The place.
 * @return 0 if it is not valid.
 */
int notes_box_read(const char *text, NotesBox *box);

/**
 * @brief Write a place as a text.
 * @param box The place; numbers from 0 to 99999.
 * @param[out] text Room for #NOTES_BOX_TEXT characters.
 */
void notes_box_write(const NotesBox *box, char *text);

#endif
