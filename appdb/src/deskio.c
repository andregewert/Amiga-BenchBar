/**
 * @file deskio.c
 * @brief Reads and writes the text of a desktop file.
 */
#include <exec/types.h>
#include <dos/dos.h>

#include <proto/dos.h>
#include <proto/exec.h>

#include <string.h>

#include "deskio.h"

LONG deskio_load(const char *file, char *text)
{
    BPTR fh = Open((STRPTR)file, MODE_OLDFILE);
    LONG len, error = 0;

    if (!fh) return IoErr();
    len = Read(fh, text, DESKIO_MAX + 1);
    if (len < 0) error = IoErr();
    else if (len > DESKIO_MAX) error = ERROR_OBJECT_TOO_LARGE;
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

/**
 * @brief Make the name of the temporary file.
 *
 * It has the address of the process, since AppDb and AppDbEditor may write
 * at the same time.
 *
 * @param[out] name The name, 24 bytes.
 */
static void temp_name(char *name)
{
    ULONG n = (ULONG)FindTask(NULL);
    char *d;

    strcpy(name, "AppDb-00000000.tmp");
    for (d = name + 13; n; n >>= 4) *d-- = "0123456789ABCDEF"[n & 15];
}

LONG deskio_save(const char *file, const char *text)
{
    char temp[24];
    BPTR fh;
    LONG len = strlen(text), error = 0;

    temp_name(temp);
    if (!(fh = Open((STRPTR)temp, MODE_NEWFILE))) return IoErr();
    if (Write(fh, (APTR)text, len) != len) error = IoErr();
    if (!Close(fh) && !error) error = IoErr();
    if (!error) copy_attributes(file, temp);
    if (!error && !DeleteFile((STRPTR)file)) {
        error = IoErr();
        if (error == ERROR_OBJECT_NOT_FOUND) error = 0;
    }
    if (!error && !Rename((STRPTR)temp, (STRPTR)file)) return IoErr();
    if (error) {
        /* it may have got a set protection against deletion */
        SetProtection((STRPTR)temp, 0);
        DeleteFile((STRPTR)temp);
    }
    return error;
}
