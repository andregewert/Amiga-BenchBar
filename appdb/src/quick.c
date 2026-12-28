/**
 * @file quick.c
 * @brief Changes the quick launch area: writes the desktop files.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>

#include <proto/dos.h>
#include <proto/exec.h>

#include <string.h>

#include "appdb.h"
#include "deskfile.h"
#include "deskio.h"
#include "desktop.h"
#include "packlist.h"
#include "quick.h"

#define SUFFIX    ".desktop"    /**< end of the file names */
#define FILE_SIZE 120           /**< room for a file name */
#define MAX_QUICK 100           /**< most applications in the area */

/**
 * @brief Write the place of an application into its file.
 * @param id Its id.
 * @param place The place, 0 for none.
 * @param text Buffer for the text, #DESKIO_MAX + 1 bytes.
 * @param spare A second one.
 * @return An APPDB_... result.
 */
static LONG write_place(const char *id, ULONG place, char *text, char *spare)
{
    char file[FILE_SIZE], digits[12], now[12], on[8], *d = digits + sizeof digits - 1, *t;

    if (strlen(id) + sizeof SUFFIX > sizeof file) return APPDB_FAILED;
    strcpy(file, id);
    strcat(file, SUFFIX);
    if (deskio_load(file, text)) return APPDB_FAILED;
    *d = 0;
    for (; place; place /= 10) *--d = '0' + place % 10;     /* "" for 0 */
    deskfile_get(text, "X-Amiga-QuickLaunch", on, sizeof on);
    deskfile_get(text, "X-Amiga-QuickLaunchPosition", now, sizeof now);
    if (!strcmp(on, *d ? "true" : "") && !strcmp(now, d)) return APPDB_OK;
    if (!deskfile_set(text, "X-Amiga-QuickLaunch", *d ? "true" : "", spare, DESKIO_MAX + 1))
        return APPDB_FAILED;
    t = text;
    text = spare;
    spare = t;
    if (!deskfile_set(text, "X-Amiga-QuickLaunchPosition", d, spare, DESKIO_MAX + 1) ||
        deskio_save(file, spare))
        return APPDB_FAILED;
    return APPDB_OK;
}

LONG quick_set(const char *drawer, const AppList *apps, const char *id, ULONG place)
{
    static short order[MAX_QUICK];
    LONG result = APPDB_OK;
    char *buffers;
    BPTR lock, old;
    ULONG app;
    int i, n;

    for (app = 0; app < apps->count && latin1_icmp(apps->entry[app]->id, id); app++) ;
    if (app == apps->count) return APPDB_NOTFOUND;
    if ((n = packlist_order(apps, app, place, order, MAX_QUICK)) < 0) return APPDB_FAILED;
    if (!(buffers = AllocVec(2 * (DESKIO_MAX + 1), MEMF_ANY))) return APPDB_NOMEM;
    if ((lock = Lock((STRPTR)drawer, ACCESS_READ))) {
        old = CurrentDir(lock);
        if (!place) result = write_place(apps->entry[app]->id, 0, buffers, buffers + DESKIO_MAX + 1);
        for (i = 0; i < n && result == APPDB_OK; i++)
            result = write_place(apps->entry[order[i]]->id, i + 1, buffers, buffers + DESKIO_MAX + 1);
        CurrentDir(old);
        UnLock(lock);
    } else {
        result = APPDB_FAILED;
    }
    FreeVec(buffers);
    return result;
}
