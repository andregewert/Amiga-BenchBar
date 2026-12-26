/**
 * @file themefile.c
 * @brief Reads the file of the theme and watches it.
 *
 * The file is read from ENVARC: or its own place, not from a copy in ENV:.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/notify.h>

#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/utility.h>

#include <string.h>

#include "settings.h"
#include "themefile.h"

#define FILE_MAX 8192   /**< a longer file is cut */

static struct NotifyRequest notify; /**< watches the file */
static BOOL notifying;              /**< whether it is active */
static BYTE notify_bit = -1;        /**< signal for changes */

/** Path of the watched file, belongs to notify. */
static char watched[sizeof THEME_DRAWER + THEME_SIZE + sizeof THEME_SUFFIX];

void themefile_open(void)
{
    notify_bit = AllocSignal(-1);
}

/** @brief Stop watching the present file. */
static void unwatch(void)
{
    if (notifying) EndNotify(&notify);
    notifying = FALSE;
    watched[0] = 0;
}

void themefile_close(void)
{
    unwatch();
    if (notify_bit != -1) FreeSignal(notify_bit);
    notify_bit = -1;
}

ULONG themefile_signal(void)
{
    return notifying ? 1UL << notify_bit : 0;
}

/**
 * @brief Watch another file. It need not exist.
 * @param path Its path.
 */
static void watch(const char *path)
{
    if (!strcmp(path, watched)) return;
    unwatch();
    strcpy(watched, path);
    if (notify_bit == -1) return;
    memset(&notify, 0, sizeof notify);
    notify.nr_Name = (STRPTR)watched;
    notify.nr_Flags = NRF_SEND_SIGNAL;
    notify.nr_stuff.nr_Signal.nr_Task = FindTask(NULL);
    notify.nr_stuff.nr_Signal.nr_SignalNum = notify_bit;
    notifying = StartNotify(&notify) != 0;
}

/**
 * @brief Make the path of a theme.
 * @param name The setting.
 * @param[out] path The path, as large as watched.
 */
static void find_path(const char *name, char *path)
{
    static const char suffix[] = THEME_SUFFIX;
    int len;

    path[0] = 0;
    if (!strchr(name, ':') && !strchr(name, '/')) strcpy(path, THEME_DRAWER);
    strcat(path, name);
    len = strlen(path) - (sizeof suffix - 1);
    if (len < 0 || Stricmp((STRPTR)path + len, (STRPTR)suffix)) strcat(path, suffix);
}

/**
 * @brief Complete the path of a picture that is relative to the theme.
 * @param theme Path of the theme.
 * @param[in,out] picture The path; becomes "" if it is too long.
 */
static void complete_path(const char *theme, char *picture)
{
    char path[THEME_PATH];
    int len = (char *)PathPart((STRPTR)theme) - theme;

    if (!*picture || strchr(picture, ':')) return;
    /* all bytes count when themes are compared */
    memset(path, 0, sizeof path);
    if (len < THEME_PATH) memcpy(path, theme, len);
    if (len >= THEME_PATH || !AddPart((STRPTR)path, (STRPTR)picture, sizeof path)) path[0] = 0;
    memset(picture, 0, THEME_PATH);
    strcpy(picture, path);
}

BOOL themefile_read(const char *name, Theme *t)
{
    char path[sizeof watched], *text;
    Theme *fresh;
    BOOL changed = FALSE;
    BPTR file = 0;
    LONG len = 0;

    if (*name) {
        find_path(name, path);
        watch(path);                /* before reading: no change is missed */
        file = Open((STRPTR)path, MODE_OLDFILE);
        if (!file && IoErr() != ERROR_OBJECT_NOT_FOUND && IoErr() != ERROR_DIR_NOT_FOUND &&
            IoErr() != ERROR_DEVICE_NOT_MOUNTED)
            return FALSE;
    } else {
        unwatch();
    }
    if ((fresh = AllocVec(sizeof *fresh + FILE_MAX + 1, MEMF_ANY))) {
        text = (char *)(fresh + 1);
        if (file) len = Read(file, text, FILE_MAX);
        if (len >= 0) {
            text[len] = 0;
            theme_parse(text, fresh);
            if (file) {
                complete_path(path, fresh->bar_pattern);
                complete_path(path, fresh->menu_pattern);
            }
            if ((changed = memcmp(fresh, t, sizeof *t) != 0)) *t = *fresh;
        }
        FreeVec(fresh);
    }
    if (file) Close(file);
    return changed;
}
