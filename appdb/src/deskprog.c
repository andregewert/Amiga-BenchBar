/**
 * @file deskprog.c
 * @brief Programs for which desktop files are made.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/doshunks.h>

#include <proto/dos.h>
#include <proto/exec.h>

#include <string.h>

#include "deskfile.h"
#include "deskio.h"
#include "deskprog.h"
#include "desktop.h"

#define SUFFIX    ".desktop"    /**< end of the file names */
#define MAX_VALUE 512           /**< longest command, the limit of AppDb */

BPTR deskprog_drawer(const char *drawer)
{
    BPTR lock = Lock((STRPTR)drawer, ACCESS_READ);

    if (!lock && IoErr() == ERROR_OBJECT_NOT_FOUND && (lock = CreateDir((STRPTR)drawer))) {
        /* the lock of CreateDir() is exclusive, AppDb could not read the drawer */
        UnLock(lock);
        lock = Lock((STRPTR)drawer, ACCESS_READ);
    }
    return lock;
}

void deskprog_use_sys(char *path)
{
    char sys[DESKPROG_PATH];
    BPTR lock = Lock((STRPTR)"SYS:", ACCESS_READ);
    size_t n;

    if (!lock) return;
    if (NameFromLock(lock, (STRPTR)sys, sizeof sys) && (n = strlen(sys)) >= 4 &&
        sys[n - 1] == ':' && !strncmp(path, sys, n)) {
        memmove(path + 4, path + n, strlen(path + n) + 1);
        memcpy(path, "SYS:", 4);
    }
    UnLock(lock);
}

int deskprog_kind(const char *path)
{
    BPTR lock = Lock((STRPTR)path, ACCESS_READ), fh;
    struct FileInfoBlock *fib;
    ULONG magic = 0;
    int kind = PROG_NONE;

    if (!lock) return kind;
    if ((fib = AllocDosObject(DOS_FIB, NULL))) {
        if (Examine(lock, fib) && fib->fib_DirEntryType < 0) kind = PROG_PROJECT;
        FreeDosObject(DOS_FIB, fib);
    }
    UnLock(lock);
    if (kind == PROG_PROJECT && (fh = Open((STRPTR)path, MODE_OLDFILE))) {
        if (Read(fh, &magic, sizeof magic) == sizeof magic && magic == HUNK_HEADER)
            kind = PROG_FILE;
        Close(fh);
    }
    return kind;
}

BOOL deskprog_has_icon(const char *path)
{
    char name[DESKPROG_PATH + 5];
    BPTR lock;

    if (strlen(path) >= DESKPROG_PATH) return FALSE;
    strcpy(name, path);
    strcat(name, ".info");
    if (!(lock = Lock((STRPTR)name, ACCESS_READ))) return FALSE;
    UnLock(lock);
    return TRUE;
}

BOOL deskprog_starts(const char *command, BPTR lock, const char *file)
{
    static char program[MAX_VALUE], line[MAX_VALUE];
    LONG same = LOCK_DIFFERENT;
    BPTR other;
    int nargs;

    /* most entries drop out by the name, without asking the disk */
    if (desktop_exec(command, "", program, line, MAX_VALUE, &nargs) != DESKTOP_OK || nargs ||
        !strpbrk(program, ":/") || latin1_icmp((const char *)FilePart((STRPTR)program), file))
        return FALSE;
    if ((other = Lock((STRPTR)program, ACCESS_READ))) {
        same = SameLock(lock, other);
        UnLock(other);
    }
    return same == LOCK_SAME;
}

LONG deskprog_find(const char *path, char *text, char *file)
{
    static char command[MAX_VALUE];
    struct Process *self = (struct Process *)FindTask(NULL);
    APTR old_window = self->pr_WindowPtr;
    struct FileInfoBlock *fib = AllocDosObject(DOS_FIB, NULL);
    BPTR program = Lock((STRPTR)path, ACCESS_READ), drawer = 0;
    LONG error = 0;

    *file = 0;
    /* an entry may name a volume that is not there: no requesters */
    self->pr_WindowPtr = (APTR)-1;
    if (!fib) {
        error = ERROR_NO_FREE_STORE;
    } else if (!program || !(drawer = Lock((STRPTR)"", ACCESS_READ)) || !Examine(drawer, fib)) {
        error = IoErr();
    } else {
        while (!*file && ExNext(drawer, fib)) {
            const char *name = (const char *)fib->fib_FileName;
            LONG len = strlen(name), suffix = strlen(SUFFIX);

            if (fib->fib_DirEntryType >= 0 || len <= suffix || len >= DESKPROG_FILE ||
                latin1_icmp(name + len - suffix, SUFFIX) || deskio_load(name, text))
                continue;
            deskfile_get(text, "Exec", command, sizeof command);
            if (deskprog_starts(command, program, (const char *)FilePart((STRPTR)path))) strcpy(file, name);
        }
        if (!*file && IoErr() != ERROR_NO_MORE_ENTRIES) error = IoErr();
    }
    if (drawer) UnLock(drawer);
    if (program) UnLock(program);
    self->pr_WindowPtr = old_window;
    if (fib) FreeDosObject(DOS_FIB, fib);
    return error;
}

BOOL deskprog_new_name(const char *name, char *file)
{
    int number;

    for (number = 0; number < 1000; number += number ? 1 : 2) {
        BPTR lock;

        deskfile_name(name, number, file);
        if (!(lock = Lock((STRPTR)file, ACCESS_READ))) return IoErr() == ERROR_OBJECT_NOT_FOUND;
        UnLock(lock);
    }
    return FALSE;
}
