/**
 * @file notefile.h
 * @brief The files of Notes: the text and the place of the window.
 *
 * Both are in ENVARC:BenchBar, so nothing has to be copied to ENV: at each start.
 */
#ifndef NOTEFILE_H
#define NOTEFILE_H

#include <exec/types.h>

#include "notes.h"

#define NOTES_FILE "ENVARC:BenchBar/Notes"      /**< the text */

/**
 * @brief Read the text.
 * @param[out] text The text with a NUL at its end, to be freed with FreeVec();
 *                  NULL if there is none.
 * @return 0 or the DOS error code. No file is not an error.
 */
LONG notefile_read(char **text);

/**
 * @brief Write the text.
 *
 * The old file is only deleted once the new one is complete. If something
 * happens in between, notefile_read() finds the new one.
 *
 * @param text The text.
 * @param length Its length without line ends at the end; 0 deletes the file.
 * @return 0 or the DOS error code.
 */
LONG notefile_write(const char *text, LONG length);

/**
 * @brief Read the place of the window.
 * @param[out] box The place.
 * @return FALSE if there is none.
 */
BOOL notefile_read_box(NotesBox *box);

/**
 * @brief Write the place of the window. Failures do not matter.
 * @param box The place.
 */
void notefile_write_box(const NotesBox *box);

#endif
