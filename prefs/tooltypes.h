/**
 * @file tooltypes.h
 * @brief The tooltypes of an icon as lines that can be edited (portable).
 *
 * As in the window with the information of the Workbench, a tooltype in
 * brackets is switched off. Here the brackets are a flag of the line.
 *
 * NewIcons keep their pictures in tooltypes. These lines are not shown, and
 * tooltypes_write() puts them back unchanged at the end.
 */
#ifndef TOOLTYPES_H
#define TOOLTYPES_H

#define TOOLTYPE_MAX  48    /**< most lines that can be edited */
#define TOOLTYPE_SIZE 256   /**< size of a line with NUL, without the brackets */

/** A tooltype. */
typedef struct ToolType {
    char text[TOOLTYPE_SIZE];       /**< its text without brackets */
    int on;                         /**< whether it is switched on */
} ToolType;

/** The tooltypes of an icon. */
typedef struct ToolTypes {
    int count;                      /**< their number */
    ToolType line[TOOLTYPE_MAX];    /**< the lines */
} ToolTypes;

/**
 * @brief Read the tooltypes of an icon.
 * @param[out] t The lines.
 * @param array The tooltypes of the icon, NULL at the end; or NULL.
 * @return 0 if there are too many or one is too long: They would be lost when
 *         writing.
 */
int tooltypes_read(ToolTypes *t, char *const *array);

/**
 * @brief Change the text of a line.
 *
 * If it is in brackets, they are removed and the line is switched off.
 *
 * @param[in,out] line The line.
 * @param text The new text; the rest of one that is too long is cut off.
 */
void tooltypes_set(ToolType *line, const char *text);

/**
 * @brief Append an empty line that is switched on.
 * @param t The lines.
 * @return Its place, -1 if there is no room.
 */
int tooltypes_add(ToolTypes *t);

/**
 * @brief Remove a line.
 * @param t The lines.
 * @param i Its place.
 */
void tooltypes_remove(ToolTypes *t, int i);

/**
 * @brief Ask how much room tooltypes_write() needs.
 * @param t The lines.
 * @param old The present tooltypes of the icon, or NULL.
 * @param[out] pointers The number of pointers.
 * @return The number of characters.
 */
unsigned long tooltypes_room(const ToolTypes *t, char *const *old, unsigned long *pointers);

/**
 * @brief Make the tooltypes for the icon. Empty lines are left out.
 * @param t The lines.
 * @param old The present tooltypes, or NULL. Those of the pictures are taken
 *            over: the new array points to them.
 * @param[out] array The new tooltypes, NULL at the end.
 * @param[out] text Room for the texts of the lines, see tooltypes_room().
 */
void tooltypes_write(const ToolTypes *t, char *const *old, char **array, char *text);

/**
 * @brief Compare two arrays of tooltypes.
 * @param a The one, or NULL.
 * @param b The other one, or NULL.
 * @return Non-zero if they are equal.
 */
int tooltypes_same(char *const *a, char *const *b);

#endif
