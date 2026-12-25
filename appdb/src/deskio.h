/**
 * @file deskio.h
 * @brief Reads and writes the text of a desktop file.
 *
 * Used by AppDb and AppDbEditor. All names are relative to the current
 * directory.
 */
#ifndef DESKIO_H
#define DESKIO_H

#include <exec/types.h>

#define DESKIO_MAX 32768    /**< largest desktop file */

/**
 * @brief Read a file.
 * @param file Its name.
 * @param[out] text The text, room for #DESKIO_MAX characters and NUL.
 * @return 0 or the DOS error code.
 */
LONG deskio_load(const char *file, char *text);

/**
 * @brief Write a file.
 *
 * Writes a temporary file first, so that the old one is not lost when the
 * disk is full. Comment and protection bits of the old file are kept.
 *
 * @param file Its name.
 * @param text The text.
 * @return 0 or the DOS error code.
 */
LONG deskio_save(const char *file, const char *text);

#endif
