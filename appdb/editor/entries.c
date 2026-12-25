/**
 * @file entries.c
 * @brief The desktop files of the current directory: list, read, write.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dosextens.h>

#include <proto/dos.h>
#include <proto/exec.h>

#include <string.h>

#include "deskfile.h"
#include "desktop.h"
#include "entries.h"

#define SUFFIX     ".desktop"           /**< end of the file names */
#define TEMP_FILE  "AppDbEditor.tmp"    /**< written first, then renamed */
#define MAX_VALUE  512                  /**< longest name or command that is shown */

static APTR pool;       /**< memory of the list or NULL */

/**
 * @brief Copy a string into the pool.
 * @param s The string.
 * @return The copy, "" if there is no memory.
 */
static const char *copy_string(const char *s)
{
    char *copy = AllocPooled(pool, strlen(s) + 1);

    return copy ? strcpy(copy, s) : "";
}

/**
 * @brief Test whether a program exists, by the same rule as AppDb.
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
 * @brief Find out what AppDb thinks about a file.
 * @param text The file, modified.
 * @param langs The user's languages.
 * @param nlangs Their number.
 * @return An enum EntryNote.
 */
static int judge(char *text, const char *const *langs, int nlangs)
{
    static char program[MAX_VALUE], command[MAX_VALUE];
    DesktopFile file;
    int nargs;

    switch (desktop_parse(text, langs, nlangs, &file)) {
    case DESKTOP_OK: break;
    case DESKTOP_IGNORE: return NOTE_HIDDEN;
    default: return NOTE_FAULTY;
    }
    if (desktop_exec(file.exec, file.app.name, program, command, MAX_VALUE, &nargs) != DESKTOP_OK)
        return NOTE_FAULTY;
    if (file.app.flags & APPF_NODISPLAY) return NOTE_HIDDEN;
    return file.try_exec && !exists(file.try_exec) ? NOTE_MISSING : NOTE_NONE;
}

/**
 * @brief Insert a file into the sorted list.
 * @param first The list.
 * @param file Name of the file.
 * @param text Its text, modified.
 * @param langs The user's languages.
 * @param nlangs Their number.
 * @return FALSE if there is no memory.
 */
static BOOL insert(Entry **first, const char *file, char *text, const char *const *langs, int nlangs)
{
    static char value[MAX_VALUE];
    char key[DESKFILE_KEY];
    Entry *e;

    if (deskfile_get(text, "Type", value, sizeof value) && *value && strcmp(value, "Application"))
        return TRUE;
    if (!(e = AllocPooled(pool, sizeof *e))) return FALSE;
    e->file = copy_string(file);
    deskfile_key(text, "Name", langs, nlangs, key);
    deskfile_get(text, key, value, sizeof value);
    e->name = *value ? copy_string(value) : e->file;
    deskfile_get(text, "Exec", value, sizeof value);
    e->command = copy_string(value);
    deskfile_get(text, "Categories", value, sizeof value);
    e->category = deskfile_category(value);
    e->note = judge(text, langs, nlangs);
    while (*first && latin1_collate((*first)->name, e->name) <= 0) first = &(*first)->next;
    e->next = *first;
    *first = e;
    return TRUE;
}

LONG entries_read(const char *const *langs, int nlangs, Entry **first)
{
    struct Process *self = (struct Process *)FindTask(NULL);
    APTR old_window = self->pr_WindowPtr;
    struct FileInfoBlock *fib = AllocDosObject(DOS_FIB, NULL);
    char *text = AllocVec(ENTRY_MAX + 1, MEMF_ANY);
    BPTR lock = 0;
    LONG error = 0;

    *first = NULL;
    entries_free();
    pool = CreatePool(MEMF_ANY, 8192, 4096);
    /* TryExec may name a volume that is not there: no requesters */
    self->pr_WindowPtr = (APTR)-1;
    if (!fib || !text || !pool) {
        error = ERROR_NO_FREE_STORE;
    } else if (!(lock = Lock((STRPTR)"", ACCESS_READ)) || !Examine(lock, fib)) {
        error = IoErr();
    } else {
        while (!error && ExNext(lock, fib)) {
            const char *name = (const char *)fib->fib_FileName;
            LONG len = strlen(name), suffix = strlen(SUFFIX);

            if (fib->fib_DirEntryType >= 0 || len <= suffix ||
                latin1_icmp(name + len - suffix, SUFFIX))
                continue;
            if (entry_load(name, text)) *text = 0;      /* shown as faulty */
            if (!insert(first, name, text, langs, nlangs)) error = ERROR_NO_FREE_STORE;
        }
        if (!error && IoErr() != ERROR_NO_MORE_ENTRIES) error = IoErr();
    }
    if (lock) UnLock(lock);
    self->pr_WindowPtr = old_window;
    if (text) FreeVec(text);
    if (fib) FreeDosObject(DOS_FIB, fib);
    return error;
}

const Entry *entries_find(const Entry *first, const char *path)
{
    static char program[MAX_VALUE], command[MAX_VALUE];
    struct Process *self = (struct Process *)FindTask(NULL);
    APTR old_window = self->pr_WindowPtr;
    BPTR lock = Lock((STRPTR)path, ACCESS_READ), other;
    const char *file = (const char *)FilePart((STRPTR)path);
    int nargs;

    if (!lock) return NULL;
    self->pr_WindowPtr = (APTR)-1;
    for (; first; first = first->next) {
        LONG same = LOCK_DIFFERENT;

        /* most entries drop out by the name, without asking the disk */
        if (desktop_exec(first->command, "", program, command, MAX_VALUE, &nargs) != DESKTOP_OK ||
            nargs || !strpbrk(program, ":/") ||
            latin1_icmp((const char *)FilePart((STRPTR)program), file))
            continue;
        if ((other = Lock((STRPTR)program, ACCESS_READ))) {
            same = SameLock(lock, other);
            UnLock(other);
        }
        if (same == LOCK_SAME) break;
    }
    self->pr_WindowPtr = old_window;
    UnLock(lock);
    return first;
}

void entries_free(void)
{
    if (pool) DeletePool(pool);
    pool = NULL;
}

LONG entry_load(const char *file, char *text)
{
    BPTR fh = Open((STRPTR)file, MODE_OLDFILE);
    LONG len, error = 0;

    if (!fh) return IoErr();
    len = Read(fh, text, ENTRY_MAX + 1);
    if (len < 0) error = IoErr();
    else if (len > ENTRY_MAX) error = ERROR_OBJECT_TOO_LARGE;
    /* no text file: what follows the NUL would be lost when writing */
    else if (memchr(text, 0, len)) error = ERROR_OBJECT_WRONG_TYPE;
    else text[len] = 0;
    Close(fh);
    return error;
}

/**
 * @brief Give a file the comment and the protection bits of another one.
 * @param from The other file; nothing happens if it does not exist.
 * @param to The file.
 */
static void copy_attributes(const char *from, const char *to)
{
    struct FileInfoBlock *fib = AllocDosObject(DOS_FIB, NULL);
    BPTR lock = fib ? Lock((STRPTR)from, ACCESS_READ) : 0;

    if (lock) {
        if (Examine(lock, fib)) {
            if (fib->fib_Comment[0]) SetComment((STRPTR)to, fib->fib_Comment);
            SetProtection((STRPTR)to, fib->fib_Protection & ~FIBF_ARCHIVE);
        }
        UnLock(lock);
    }
    if (fib) FreeDosObject(DOS_FIB, fib);
}

LONG entry_save(const char *file, const char *text)
{
    BPTR fh = Open((STRPTR)TEMP_FILE, MODE_NEWFILE);
    LONG len = strlen(text), error = 0;

    if (!fh) return IoErr();
    if (Write(fh, (APTR)text, len) != len) error = IoErr();
    if (!Close(fh) && !error) error = IoErr();
    if (!error) copy_attributes(file, TEMP_FILE);
    if (!error && !DeleteFile((STRPTR)file)) {
        error = IoErr();
        if (error == ERROR_OBJECT_NOT_FOUND) error = 0;
    }
    if (!error && !Rename((STRPTR)TEMP_FILE, (STRPTR)file)) return IoErr();
    if (error) {
        /* it may have got a set protection against deletion */
        SetProtection((STRPTR)TEMP_FILE, 0);
        DeleteFile((STRPTR)TEMP_FILE);
    }
    return error;
}

BOOL entry_new_name(const char *name, char *file)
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
