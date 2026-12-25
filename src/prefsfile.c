/**
 * @file prefsfile.c
 * @brief Reads the settings file and watches it.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/notify.h>

#include <proto/dos.h>
#include <proto/exec.h>

#include "prefsfile.h"

#define MAX_FILE 4096   /**< only this much of the file is read */

static struct NotifyRequest notify; /**< watches the file */
static BOOL notifying;              /**< whether it is active */
static BYTE notify_bit = -1;        /**< signal for changes */

void prefsfile_open(void)
{
    BPTR lock = Lock((STRPTR)PREFS_DRAWER, ACCESS_READ);

    /* without the drawer the file cannot be watched */
    if (!lock) lock = CreateDir((STRPTR)PREFS_DRAWER);
    if (lock) UnLock(lock);
    if ((notify_bit = AllocSignal(-1)) == -1) return;
    notify.nr_Name = (STRPTR)PREFS_FILE;
    notify.nr_Flags = NRF_SEND_SIGNAL;
    notify.nr_stuff.nr_Signal.nr_Task = FindTask(NULL);
    notify.nr_stuff.nr_Signal.nr_SignalNum = notify_bit;
    notifying = StartNotify(&notify) != 0;
}

void prefsfile_close(void)
{
    if (notifying) EndNotify(&notify);
    if (notify_bit != -1) FreeSignal(notify_bit);
    notifying = FALSE;
    notify_bit = -1;
}

ULONG prefsfile_signal(void)
{
    return notifying ? 1UL << notify_bit : 0;
}

BOOL prefsfile_read(Settings *s)
{
    char *text;
    BPTR file;
    LONG len;

    if (!(file = Open((STRPTR)PREFS_FILE, MODE_OLDFILE))) {
        if (IoErr() != ERROR_OBJECT_NOT_FOUND) return FALSE;
        settings_defaults(s);
        return TRUE;
    }
    len = -1;
    if ((text = AllocVec(MAX_FILE + 1, MEMF_ANY))) len = Read(file, text, MAX_FILE);
    Close(file);
    if (len >= 0) {
        text[len] = 0;
        settings_defaults(s);
        settings_parse(text, s);
    }
    if (text) FreeVec(text);
    return len >= 0;
}
