/**
 * @file entries.h
 * @brief The desktop files of the current directory: list, read, write.
 *
 * All names are relative to the current directory, which main.c sets to the
 * applications drawer.
 */
#ifndef ENTRIES_H
#define ENTRIES_H

#include <exec/types.h>

#define ENTRY_MAX 32768     /**< largest desktop file, as in AppDb */

/** What the user should know about an entry. */
enum EntryNote {
    NOTE_NONE,      /**< nothing, it is in the menu */
    NOTE_HIDDEN,    /**< not shown in the menu */
    NOTE_MISSING,   /**< not shown because the program of TryExec is missing */
    NOTE_FAULTY     /**< AppDb does not accept the file */
};

/** A desktop file. */
typedef struct Entry {
    struct Entry *next;     /**< the next one, sorted by name */
    const char *file;       /**< name of the file */
    const char *name;       /**< name in the user's language, or that of the file */
    const char *command;    /**< value of Exec */
    int category;           /**< enum MainCategory */
    int note;               /**< enum EntryNote */
} Entry;

/**
 * @brief Read all desktop files. Entries of other types than Application are left out.
 * @param langs The user's languages, the preferred one first.
 * @param nlangs Their number.
 * @param[out] first The first entry or NULL.
 * @return 0 or the DOS error code; the list may be used in any case. It stays
 *         valid until the next call or entries_free().
 */
LONG entries_read(const char *const *langs, int nlangs, Entry **first);

/**
 * @brief Find the entry that starts a certain program without arguments.
 * @param first The list.
 * @param path Path of the program; another way to the same file fits, too.
 * @return The entry or NULL.
 */
const Entry *entries_find(const Entry *first, const char *path);

/** @brief Free the list. */
void entries_free(void);

/**
 * @brief Read a file.
 * @param file Its name.
 * @param[out] text The text, room for #ENTRY_MAX characters and NUL.
 * @return 0 or the DOS error code.
 */
LONG entry_load(const char *file, char *text);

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
LONG entry_save(const char *file, const char *text);

/**
 * @brief Find a name for a new file that is not in use.
 * @param name Name of the program.
 * @param[out] file The name of the file, at least 31 bytes.
 * @return FALSE if there is none.
 */
BOOL entry_new_name(const char *name, char *file);

#endif
