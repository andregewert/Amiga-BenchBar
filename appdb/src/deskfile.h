/**
 * @file deskfile.h
 * @brief Changes single keys in the text of a desktop file (portable).
 *
 * desktop_parse() (desktop.h) reads a file for starting programs and drops
 * the rest. The editor has to keep that rest: comments, unknown keys,
 * translations and other groups stay as they are, only the lines of changed
 * keys are written again. The functions here find a key in the same way as
 * the parser: only in [Desktop Entry], and the last of several equal lines
 * counts.
 */
#ifndef DESKFILE_H
#define DESKFILE_H

/** Longest key with its language, including NUL. */
#define DESKFILE_KEY 80

/** The main categories, in the order of the submenus of BenchBar. */
enum MainCategory {
    MAIN_UTILITY,       /**< Utility */
    MAIN_DEVELOPMENT,   /**< Development */
    MAIN_EDUCATION,     /**< Education */
    MAIN_GAME,          /**< Game */
    MAIN_GRAPHICS,      /**< Graphics */
    MAIN_NETWORK,       /**< Network */
    MAIN_OFFICE,        /**< Office */
    MAIN_SCIENCE,       /**< Science */
    MAIN_MEDIA,         /**< AudioVideo, also Audio and Video */
    MAIN_SYSTEM,        /**< System */
    MAIN_SETTINGS,      /**< Settings */
    MAIN_OTHER,         /**< none of them */
    MAIN_COUNT          /**< number of values */
};

/**
 * @brief Find the line of a translatable key that the user sees.
 * @param text The file.
 * @param key The key without language, e.g. "Name".
 * @param langs The user's languages, the preferred one first.
 * @param nlangs Their number.
 * @param[out] full The key with its language, e.g. "Name[deutsch]", or just
 *             the key if there is no fitting translation; #DESKFILE_KEY bytes.
 */
void deskfile_key(const char *text, const char *key, const char *const *langs, int nlangs,
                  char *full);

/**
 * @brief Read the value of a key, without escape sequences.
 * @param text The file.
 * @param key The key, with language if it has one.
 * @param[out] out The value, "" if the key is missing; cut if it is too long.
 * @param size Size of the buffer.
 * @return Non-zero if there is such a key.
 */
int deskfile_get(const char *text, const char *key, char *out, int size);

/**
 * @brief Make a new text with another value for a key.
 *
 * The new line takes the place of the old one. A new key goes to the end of
 * the group; the group is made if it is missing.
 *
 * @param text The file.
 * @param key The key, with language if it has one.
 * @param value The value; NULL or "" removes the key.
 * @param[out] out The new text, not the same buffer as text.
 * @param size Size of the buffer.
 * @return 0 if it does not fit.
 */
int deskfile_set(const char *text, const char *key, const char *value, char *out, int size);

/**
 * @brief The main category that decides about the submenu.
 * @param categories Value of Categories.
 * @return An enum MainCategory.
 */
int deskfile_category(const char *categories);

/**
 * @brief Find a main category by its name.
 * @param name The name as in the desktop files, or an English name as in the
 *             start menu (Accessories, Games, Internet, Sound & Video,
 *             Preferences, Other), without regard to case.
 * @return An enum MainCategory, or -1 if there is no such category.
 */
int deskfile_find_category(const char *name);

/**
 * @brief The name of a main category in the desktop files.
 * @param category An enum MainCategory.
 * @return The name, "Other" for #MAIN_OTHER.
 */
const char *deskfile_category_name(int category);

/**
 * @brief Make the text for a program with the usual settings.
 * @param name Name of the program.
 * @param path Path of the program or project; also written as TryExec, so the entry
 *             disappears with the program.
 * @param category An enum MainCategory; #MAIN_OTHER writes none.
 * @param project Whether it is a project: only the Workbench knows its program.
 * @param[out] out The text.
 * @param spare Another buffer of the same size.
 * @param size Size of each buffer.
 * @return 0 if it does not fit.
 */
int deskfile_make(const char *name, const char *path, int category, int project, char *out,
                  char *spare, int size);

/**
 * @brief Exchange the main category, additional categories stay.
 * @param categories Value of Categories.
 * @param category The new one, an enum MainCategory; #MAIN_OTHER removes them.
 * @param[out] out The new value.
 * @param size Size of the buffer.
 * @return 0 if it does not fit.
 */
int deskfile_set_category(const char *categories, int category, char *out, int size);

/**
 * @brief Write a path as the first argument of Exec, quoted if necessary.
 * @param path The path.
 * @param[out] out The value of Exec.
 * @param size Size of the buffer.
 * @return 0 if it does not fit.
 */
int deskfile_quote(const char *path, char *out, int size);

/**
 * @brief Make the name of a new desktop file from the name of the program.
 *
 * Fits into the 30 characters of the old file system and has no characters
 * with a meaning in paths or patterns.
 *
 * @param name Name of the program.
 * @param number 0, or a number from 2 to 999 to make the name different.
 * @param[out] out The name with ".desktop", at least 31 bytes.
 */
void deskfile_name(const char *name, int number, char *out);

#endif
