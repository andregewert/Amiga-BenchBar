/**
 * @file save.c
 * @brief Writes the settings file.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>

#include <proto/dos.h>
#include <proto/exec.h>

#include <string.h>

#include "prefsfile.h"
#include "save.h"

#define PERMANENT_DRAWER "ENVARC:BenchBar"                      /**< drawer of the copy */
#define PERMANENT_FILE   PERMANENT_DRAWER "/BenchBar.prefs"     /**< the permanent copy */

/**
 * @brief Read the present file.
 * @param path Its path.
 * @param[out] text Its text, room for #PREFS_MAX characters and NUL.
 * @return 0 or the DOS error code.
 */
static LONG read_text(const char *path, char *text)
{
    BPTR file = Open((STRPTR)path, MODE_OLDFILE);
    LONG len, error = 0;

    if (!file) return IoErr();
    len = Read(file, text, PREFS_MAX + 1);
    if (len < 0) error = IoErr();
    /* the rest would be lost when writing */
    else if (len > PREFS_MAX) error = ERROR_OBJECT_TOO_LARGE;
    else text[len] = 0;
    Close(file);
    return error;
}

/**
 * @brief Write a file, make its drawer if necessary.
 * @param drawer The drawer.
 * @param path The file.
 * @param text Its new text.
 * @return 0 or the DOS error code.
 */
static LONG write_text(const char *drawer, const char *path, const char *text)
{
    BPTR lock = Lock((STRPTR)drawer, ACCESS_READ), file;
    LONG len = strlen(text), error = 0;

    if (!lock && !(lock = CreateDir((STRPTR)drawer))) return IoErr();
    UnLock(lock);
    if (!(file = Open((STRPTR)path, MODE_NEWFILE))) return IoErr();
    if (Write(file, (APTR)text, len) != len) error = IoErr();
    if (!Close(file) && !error) error = IoErr();
    return error;
}

LONG save_settings(const Settings *s, BOOL permanent)
{
    char *old = AllocVec(2 * PREFS_MAX + 2, MEMF_ANY), *text = old + PREFS_MAX + 1;
    LONG error;

    if (!old) return ERROR_NO_FREE_STORE;
    error = read_text(PREFS_FILE, old);
    if (error == ERROR_OBJECT_NOT_FOUND) error = read_text(PERMANENT_FILE, old);
    if (error == ERROR_OBJECT_NOT_FOUND) {
        old[0] = 0;
        error = 0;
    }
    if (!error && !settings_write(old, s, text, PREFS_MAX + 1)) error = ERROR_OBJECT_TOO_LARGE;
    if (!error && permanent) error = write_text(PERMANENT_DRAWER, PERMANENT_FILE, text);
    if (!error) error = write_text(PREFS_DRAWER, PREFS_FILE, text);
    FreeVec(old);
    return error;
}

void save_notify(void)
{
    char *text = AllocVec(PREFS_MAX + 2, MEMF_ANY);

    if (!text) return;
    if (!read_text(PREFS_FILE, text)) write_text(PREFS_DRAWER, PREFS_FILE, text);
    FreeVec(text);
}
