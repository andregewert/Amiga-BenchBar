/**
 * @file deskprog.h
 * @brief Programs for which desktop files are made: what a file is, whether it has
 *        an entry already, the name of a new one.
 *
 * Used by AppDbEditor and AppRun. The names of desktop files are relative to the
 * current directory, which has to be the applications drawer.
 */
#ifndef DESKPROG_H
#define DESKPROG_H

#include <exec/types.h>
#include <dos/dos.h>

#define DESKPROG_DRAWER "SYS:S/Applications"    /**< the applications drawer */
#define DESKPROG_PATH   256     /**< longest path of a program, with NUL */
#define DESKPROG_FILE   108     /**< longest name of a desktop file, with NUL */

/** What a file is. */
enum ProgramKind {
    PROG_FILE,      /**< an executable file */
    PROG_PROJECT,   /**< another file; the Workbench opens it with its default tool */
    PROG_NONE       /**< a drawer, a disk, or nothing */
};

/**
 * @brief Lock the applications drawer, make it if necessary.
 * @param drawer Its path.
 * @return The lock or 0, then IoErr() tells the reason.
 */
BPTR deskprog_drawer(const char *drawer);

/**
 * @brief Write SYS: instead of the name of the boot volume.
 *
 * So the entry still works when the volume gets another name.
 *
 * @param path The path, #DESKPROG_PATH bytes.
 */
void deskprog_use_sys(char *path);

/**
 * @brief The complete path of a file, spelled as on the disk.
 * @param path Some path of it.
 * @param[out] full The complete one, #DESKPROG_PATH bytes.
 * @return FALSE if there is no such file, see IoErr().
 */
BOOL deskprog_full_path(const char *path, char *full);

/**
 * @brief Find out what a file is.
 * @param path Its path.
 * @return An enum ProgramKind.
 */
int deskprog_kind(const char *path);

/**
 * @brief Test whether a file has an icon.
 * @param path Its path.
 * @return TRUE if it has.
 */
BOOL deskprog_has_icon(const char *path);

/**
 * @brief Test whether a command starts a certain program without arguments.
 * @param command Value of Exec.
 * @param lock A lock on the program; another way to the same file fits, too.
 * @param file Name of the program without its path.
 * @return TRUE if it does. There may be requesters for missing volumes, unless
 *         the caller has switched them off.
 */
BOOL deskprog_starts(const char *command, BPTR lock, const char *file);

/**
 * @brief Called for each desktop file by deskprog_scan().
 * @param file Name of the file.
 * @param text Its text, "" if it cannot be read.
 * @param data The caller's data.
 * @return FALSE to stop.
 */
typedef BOOL (*DeskprogUse)(const char *file, const char *text, void *data);

/**
 * @brief Read all desktop files of the current directory.
 *
 * There are no requesters for missing volumes meanwhile. The function must not
 * change the directory.
 *
 * @param text Buffer for #DESKIO_MAX characters and NUL.
 * @param use Called for each file.
 * @param data Passed on to it.
 * @return 0 or the DOS error code.
 */
LONG deskprog_scan(char *text, DeskprogUse use, void *data);

/**
 * @brief Find the desktop file for a program.
 * @param path Path of the program.
 * @param text Buffer for #DESKIO_MAX characters and NUL.
 * @param[out] file Name of the desktop file, #DESKPROG_FILE bytes; "" if there is none.
 * @return 0 or the DOS error code.
 */
LONG deskprog_find(const char *path, char *text, char *file);

/**
 * @brief Find a name for a new desktop file that is not in use.
 * @param name Name of the program.
 * @param[out] file The name of the file, at least 31 bytes.
 * @return FALSE if there is none.
 */
BOOL deskprog_new_name(const char *name, char *file);

/**
 * @brief Write the desktop file of a program, with the usual settings.
 * @param path Path of the program.
 * @param kind Its enum ProgramKind.
 * @param name Its displayed name.
 * @param category Its enum MainCategory.
 * @param text Buffer for two texts of #DESKIO_MAX characters with NUL.
 * @param[in,out] file The file to write, #DESKPROG_FILE bytes; if it is "", a new
 *                name is made and stored here.
 * @return 0 or the DOS error code.
 */
LONG deskprog_write(const char *path, int kind, const char *name, int category, char *text, char *file);

#endif
