/**
 * @file finder.c
 * @brief Finds the applets that are there.
 */
#include <exec/types.h>
#include <dos/dos.h>
#include <dos/doshunks.h>

#include <proto/dos.h>
#include <proto/exec.h>

#include <string.h>

#include "finder.h"
#include "natsort.h"

/**
 * @brief Test whether a file of the current directory is a program.
 * @param name Its name.
 * @return FALSE for icons, texts and the like.
 */
static BOOL is_program(const char *name)
{
    BPTR file = Open((STRPTR)name, MODE_OLDFILE);
    ULONG id = 0;

    if (!file) return FALSE;
    if (Read(file, &id, sizeof id) != sizeof id) id = 0;
    Close(file);
    return id == HUNK_HEADER;
}

/**
 * @brief Add the applets of a drawer.
 * @param path The drawer; it need not exist.
 * @param[in,out] l The applets.
 */
static void read_drawer(const char *path, AppletList *l)
{
    struct FileInfoBlock *fib = AllocDosObject(DOS_FIB, NULL);
    BPTR lock = Lock((STRPTR)path, ACCESS_READ), old;

    if (fib && lock && Examine(lock, fib)) {
        old = CurrentDir(lock);
        while (ExNext(lock, fib)) {
            if (fib->fib_DirEntryType < 0 && is_program((const char *)fib->fib_FileName))
                applets_add(l, (const char *)fib->fib_FileName, 0);
        }
        CurrentDir(old);
    }
    if (lock) UnLock(lock);
    if (fib) FreeDosObject(DOS_FIB, fib);
}

void find_applets(AppletList *l)
{
    int i, k;

    l->count = 0;
    read_drawer(APPLETS_OWN, l);
    read_drawer(APPLETS_DRAWER, l);
    for (i = 1; i < l->count; i++) {
        for (k = i; k > 0 && natural_compare(l->applet[k - 1].name, l->applet[k].name) > 0; k--)
            applets_move(l, k, -1);
    }
}

BOOL applet_file(const char *name, char *path, LONG size)
{
    static const char *const drawers[] = { APPLETS_OWN, APPLETS_DRAWER };
    char file[sizeof APPLETS_OWN + sizeof APPLETS_DRAWER + APPLET_NAME_SIZE];
    BOOL found = FALSE;
    int i;

    for (i = 0; i < 2 && !found; i++) {
        BPTR lock;

        strcpy(file, drawers[i]);
        strcat(file, name);
        if (!(lock = Lock((STRPTR)file, ACCESS_READ))) continue;
        /* the Workbench is told about this path, and PROGDIR: is another one there */
        found = NameFromLock(lock, (STRPTR)path, size) != 0;
        UnLock(lock);
    }
    return found;
}
