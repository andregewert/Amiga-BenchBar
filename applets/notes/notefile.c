/**
 * @file notefile.c
 * @brief The files of Notes: the text and the place of the window.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dosextens.h>

#include <proto/dos.h>
#include <proto/exec.h>

#include <string.h>

#include "notefile.h"

#define DRAWER    "ENVARC:BenchBar"     /**< the drawer */
#define NEW_FILE  NOTES_FILE ".new"     /**< the text while it is being written */
#define BOX_FILE  NOTES_FILE ".window"  /**< the place of the window */

/**
 * @brief Switch the requesters of AmigaDOS off or on again.
 * @param window New pr_WindowPtr, -1 for no requesters.
 * @return The old one.
 */
static APTR requesters(APTR window)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    APTR old = me->pr_WindowPtr;

    me->pr_WindowPtr = window;
    return old;
}

/**
 * @brief Read a file.
 * @param path Its path.
 * @param[out] text See notefile_read(); not changed on failure.
 * @return 0 or the DOS error code.
 */
static LONG read_file(const char *path, char **text)
{
    BPTR file = Open((STRPTR)path, MODE_OLDFILE);
    LONG size, error = 0;
    char *data = NULL;

    if (!file) return IoErr();
    if (Seek(file, 0, OFFSET_END) < 0 || (size = Seek(file, 0, OFFSET_BEGINNING)) < 0) {
        error = IoErr();
    } else if (!(data = AllocVec(size + 1, MEMF_ANY))) {
        error = ERROR_NO_FREE_STORE;
    } else if (Read(file, data, size) != size) {
        error = IoErr();
        if (!error) error = ERROR_SEEK_ERROR;   /* it has become shorter meanwhile */
    } else if (memchr(data, 0, size)) {
        /* not a text: what follows the NUL would be lost when writing */
        error = ERROR_OBJECT_WRONG_TYPE;
    } else {
        data[size] = 0;
    }
    Close(file);
    if (error) FreeVec(data);
    else *text = data;
    return error;
}

/**
 * @brief Write a file.
 * @param path Its path.
 * @param text The text; a line end is added.
 * @param length Its length.
 * @return 0 or the DOS error code.
 */
static LONG write_file(const char *path, const char *text, LONG length)
{
    BPTR lock = Lock((STRPTR)DRAWER, ACCESS_READ), file;
    LONG error = 0;

    if (!lock && !(lock = CreateDir((STRPTR)DRAWER))) return IoErr();
    UnLock(lock);
    if (!(file = Open((STRPTR)path, MODE_NEWFILE))) return IoErr();
    if (Write(file, (APTR)text, length) != length || Write(file, (APTR)"\n", 1) != 1) error = IoErr();
    if (!Close(file) && !error) error = IoErr();
    return error;
}

/**
 * @brief Delete a file.
 * @param path Its path.
 * @return 0, also if there is none, or the DOS error code.
 */
static LONG delete_file(const char *path)
{
    LONG error = DeleteFile((STRPTR)path) ? 0 : IoErr();

    return error == ERROR_OBJECT_NOT_FOUND ? 0 : error;
}

LONG notefile_read(char **text)
{
    APTR old = requesters((APTR)-1);
    LONG error;

    *text = NULL;
    error = read_file(NOTES_FILE, text);
    /* only there if something went wrong while the file was replaced */
    if (error == ERROR_OBJECT_NOT_FOUND) error = read_file(NEW_FILE, text);
    requesters(old);
    /* neither the file nor its drawer */
    return error == ERROR_OBJECT_NOT_FOUND || error == ERROR_DIR_NOT_FOUND ? 0 : error;
}

LONG notefile_write(const char *text, LONG length)
{
    APTR old = requesters((APTR)-1);
    LONG error = length ? write_file(NEW_FILE, text, length) : 0;

    if (error) {
        DeleteFile((STRPTR)NEW_FILE);
    } else {
        /* without a text the new file goes first: it would be taken for the notes */
        if (!length) error = delete_file(NEW_FILE);
        if (!error) error = delete_file(NOTES_FILE);
        if (!error && length && !Rename((STRPTR)NEW_FILE, (STRPTR)NOTES_FILE)) error = IoErr();
    }
    requesters(old);
    return error;
}

BOOL notefile_read_box(NotesBox *box)
{
    APTR old = requesters((APTR)-1);
    char *text;
    BOOL ok = FALSE;

    if (!read_file(BOX_FILE, &text)) {
        ok = notes_box_read(text, box) != 0;
        FreeVec(text);
    }
    requesters(old);
    return ok;
}

void notefile_write_box(const NotesBox *box)
{
    APTR old = requesters((APTR)-1);
    char text[NOTES_BOX_TEXT];

    notes_box_write(box, text);
    write_file(BOX_FILE, text, strlen(text) - 1);
    requesters(old);
}
