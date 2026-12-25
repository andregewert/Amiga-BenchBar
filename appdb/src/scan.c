/**
 * @file scan.c
 * @brief Reads the desktop files of a drawer.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>

#include <proto/dos.h>
#include <proto/exec.h>

#include <stddef.h>
#include <string.h>

#include "appdb.h"
#include "desktop.h"
#include "locale.h"
#include "packlist.h"
#include "scan.h"

#define SUFFIX      ".desktop"  /**< end of the file names */
#define MAX_FILE    32768       /**< largest desktop file */
#define MAX_COMMAND 512         /**< longest command line */

/** What does not change while a drawer is read. */
typedef struct Scan {
    APTR pool;                  /**< memory of nodes and files */
    const char *const *langs;   /**< the user's languages */
    int nlangs;                 /**< their number */
    AppNode *first;             /**< the applications */
} Scan;

/**
 * @brief Copy a string into the pool.
 * @param pool The pool.
 * @param s The string.
 * @return The copy or NULL.
 */
static char *copy_string(APTR pool, const char *s)
{
    char *copy = AllocPooled(pool, strlen(s) + 1);

    if (copy) strcpy(copy, s);
    return copy;
}

/**
 * @brief Make a path for Icon that other programs can use.
 *
 * A path without volume starts at the drawer of the desktop files.
 *
 * @param pool The pool.
 * @param icon The value.
 * @return The path or NULL.
 */
static char *icon_path(APTR pool, const char *icon)
{
    static char path[MAX_COMMAND];
    BPTR lock;
    BOOL ok;

    if (strchr(icon, ':')) return copy_string(pool, icon);
    if (!(lock = Lock((STRPTR)"", ACCESS_READ))) return NULL;
    ok = NameFromLock(lock, path, sizeof path) && AddPart(path, (STRPTR)icon, sizeof path);
    UnLock(lock);
    return ok ? copy_string(pool, path) : NULL;
}

/**
 * @brief Test whether a file exists.
 * @param path The path; a name without drawer is not checked.
 * @return FALSE if it does not exist.
 */
static BOOL exists(const char *path)
{
    BPTR lock;

    if (!strpbrk(path, ":/")) return TRUE;
    if (!(lock = Lock((STRPTR)path, ACCESS_READ))) return FALSE;
    UnLock(lock);
    return TRUE;
}

/**
 * @brief Read a desktop file of the current directory.
 * @param s The scan, gets the application.
 * @param name Name of the file.
 * @param size Its size.
 * @return 0 or the number of the message that tells what is wrong.
 */
static LONG read_file(Scan *s, const char *name, LONG size)
{
    static char program[MAX_COMMAND], command[MAX_COMMAND];
    DesktopFile file;
    AppNode *node;
    char *text, *id;
    BPTR fh;
    LONG len = -1;
    int nargs;

    if (size > MAX_FILE) return MSG_CHECK_READ;
    if (!(text = AllocPooled(s->pool, size + 1))) return MSG_CHECK_MEMORY;
    if ((fh = Open((STRPTR)name, MODE_OLDFILE))) {
        len = Read(fh, text, size);
        Close(fh);
    }
    if (len < 0) return MSG_CHECK_READ;
    text[len] = 0;

    switch (desktop_parse(text, s->langs, s->nlangs, &file)) {
    case DESKTOP_OK: break;
    case DESKTOP_IGNORE: return 0;
    case DESKTOP_NOGROUP: return MSG_CHECK_GROUP;
    default: return MSG_CHECK_KEY;
    }
    if (desktop_exec(file.exec, file.app.name, program, command, MAX_COMMAND, &nargs) != DESKTOP_OK)
        return MSG_CHECK_EXEC;
    if (file.try_exec && !exists(file.try_exec)) return MSG_CHECK_TRYEXEC;

    if (!(node = AllocPooled(s->pool, sizeof *node)) || !(id = copy_string(s->pool, name)) ||
        !(file.app.program = copy_string(s->pool, program)) ||
        !(file.app.command = copy_string(s->pool, command)))
        return MSG_CHECK_MEMORY;
    id[strlen(id) - strlen(SUFFIX)] = 0;
    file.app.id = id;
    if (file.app.icon) file.app.icon = icon_path(s->pool, file.app.icon);
    if (nargs > 0) file.app.flags |= APPF_ARGS;
    node->app = file.app;
    packlist_insert(&s->first, node);
    return 0;
}

/**
 * @brief Read all desktop files of a drawer.
 * @param s The scan.
 * @param lock Lock on the drawer.
 * @param report Print what is wrong with which file.
 */
static void read_drawer(Scan *s, BPTR lock, BOOL report)
{
    struct FileInfoBlock *fib = AllocDosObject(DOS_FIB, NULL);
    BPTR old = CurrentDir(lock);

    if (fib && Examine(lock, fib)) {
        while (ExNext(lock, fib)) {
            const char *name = (const char *)fib->fib_FileName;
            LONG len = strlen(name), suffix = strlen(SUFFIX), problem;

            if (fib->fib_DirEntryType >= 0 || len <= suffix ||
                latin1_icmp(name + len - suffix, SUFFIX))
                continue;
            problem = read_file(s, name, fib->fib_Size);
            if (problem && report) Printf((STRPTR)"%s: %s\n", (LONG)name, (LONG)S(problem));
        }
    }
    CurrentDir(old);
    if (fib) FreeDosObject(DOS_FIB, fib);
}

const AppList *scan_drawer(const char *drawer, const char *const *langs, int nlangs, BOOL report)
{
    Scan s = { NULL, langs, nlangs, NULL };
    struct AppListBlock *block;
    BPTR lock;

    if (!(s.pool = CreatePool(MEMF_ANY, 8192, 4096))) return NULL;
    if ((lock = Lock((STRPTR)drawer, ACCESS_READ))) {
        read_drawer(&s, lock, report);
        UnLock(lock);
    }
    block = AllocVec(offsetof(struct AppListBlock, list) + packlist_size(s.first), MEMF_PUBLIC);
    if (block) {
        block->users = 1;
        packlist_write(s.first, &block->list);
    }
    DeletePool(s.pool);
    return block ? &block->list : NULL;
}
