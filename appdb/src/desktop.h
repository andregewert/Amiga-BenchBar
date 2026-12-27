/**
 * @file desktop.h
 * @brief Parser of desktop files (portable).
 *
 * Follows the freedesktop.org Desktop Entry Specification 1.5
 * (https://specifications.freedesktop.org/desktop-entry/latest/) for
 * entries of the type Application, with these differences:
 * - Files are ISO-8859-1, not UTF-8.
 * - The index of a translated key is a language of locale.library, e.g.
 *   Name[deutsch], compared without case. There are no countries or modifiers.
 * - Name of the desktop for OnlyShowIn and NotShowIn is "Amiga".
 * - Own keys: X-Amiga-Launch (Workbench or Shell), X-Amiga-WindowTitle and
 *   X-Amiga-QuickLaunch (true: for a quick launch area; does not depend on
 *   NoDisplay, which is about menus). X-Amiga-QuickLaunchPosition is a number
 *   from 1 on; applications without it come last.
 * - Exec makes an AmigaDOS command line. Field codes for files and icons are
 *   removed, since a menu passes no files.
 */
#ifndef DESKTOP_H
#define DESKTOP_H

#include "applist.h"

#define QUICK_LAST 10000    /**< AppEntry.quick from the parser: no position */

/** Result of the parser. */
typedef enum DesktopError {
    DESKTOP_OK,         /**< a usable application */
    DESKTOP_IGNORE,     /**< valid, but not for us: Hidden or another type */
    DESKTOP_NOGROUP,    /**< no group [Desktop Entry] */
    DESKTOP_NOKEY,      /**< Type, Name or Exec is missing */
    DESKTOP_BADEXEC     /**< Exec has a wrong quote or field code, or is too long */
} DesktopError;

/** What the parser finds. The strings point into the text of the file. */
typedef struct DesktopFile {
    AppEntry app;           /**< the application; id, program and command are not set, quick
                                 is the position in the file, see packlist_write() */
    const char *exec;       /**< value of Exec */
    const char *try_exec;   /**< value of TryExec or NULL */
} DesktopFile;

/**
 * @brief Parse a desktop file.
 * @param text The file, terminated with NUL. It is modified and has to stay
 *             as long as the result is used.
 * @param langs The user's languages, the preferred one first.
 * @param nlangs Their number.
 * @param[out] out The result.
 * @return #DESKTOP_OK or the reason why there is no application.
 */
DesktopError desktop_parse(char *text, const char *const *langs, int nlangs, DesktopFile *out);

/**
 * @brief Turn a value of Exec into an AmigaDOS command line.
 * @param exec The value.
 * @param name Name of the application, for the field code %c.
 * @param[out] program Path of the program, without quotes.
 * @param[out] command The command line, arguments quoted where necessary.
 * @param size Size of each of the two buffers.
 * @param[out] nargs Number of arguments.
 * @return #DESKTOP_OK or #DESKTOP_BADEXEC.
 */
DesktopError desktop_exec(const char *exec, const char *name, char *program, char *command,
                          int size, int *nargs);

/**
 * @brief Append an argument to an AmigaDOS command line, quoted if necessary.
 * @param command The command line.
 * @param size Size of its buffer; two characters for each one of the argument
 *             and four more are always enough.
 * @param arg The argument.
 * @return Zero if it does not fit; the command line is useless then.
 */
int desktop_append(char *command, int size, const char *arg);

/**
 * @brief Test whether a list like "Game;Utility;" has an element.
 * @param list The list or NULL.
 * @param item The element.
 * @return Non-zero if it does.
 */
int desktop_has(const char *list, const char *item);

/**
 * @brief Compare two strings without case (ISO-8859-1).
 * @param a First string.
 * @param b Second string.
 * @return Less than, equal to or greater than 0.
 */
int latin1_icmp(const char *a, const char *b);

#endif
