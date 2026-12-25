/**
 * @file recentfile.c
 * @brief Keeps the list of the applications started last in a file.
 */
#include <exec/types.h>
#include <dos/dos.h>
#include <dos/dosextens.h>

#include <proto/dos.h>
#include <proto/exec.h>

#include <string.h>

#include "recentfile.h"

#define DRAWER "ENVARC:BenchBar"        /**< drawer of the file */
#define FILE_NAME DRAWER "/Recent"      /**< the file */

static char text[RECENT_TEXT];          /**< its text */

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

void recentfile_read(Recent *r)
{
    APTR old = requesters((APTR)-1);
    BPTR file = Open((STRPTR)FILE_NAME, MODE_OLDFILE);
    LONG len = 0;

    if (file) {
        len = Read(file, text, sizeof text - 1);
        Close(file);
    }
    requesters(old);
    text[len > 0 ? len : 0] = 0;
    recent_parse(r, text);
}

void recentfile_write(const Recent *r)
{
    APTR old = requesters((APTR)-1);
    BPTR lock, file;

    if (!r->count) {
        DeleteFile((STRPTR)FILE_NAME);
    } else {
        lock = Lock((STRPTR)DRAWER, ACCESS_READ);
        if (!lock) lock = CreateDir((STRPTR)DRAWER);
        if (lock) UnLock(lock);
        if ((file = Open((STRPTR)FILE_NAME, MODE_NEWFILE))) {
            recent_write(r, text);
            Write(file, text, strlen(text));
            Close(file);
        }
    }
    requesters(old);
}
