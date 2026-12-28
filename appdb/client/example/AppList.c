/**
 * @file AppList.c
 * @brief Example for appdb.h: lists the applications and waits for changes.
 *
 * For the Shell. Without arguments it prints all applications, and again whenever a
 * desktop file is added, changed or deleted, until Ctrl-C. With a name it starts this
 * application, with files if there are some:
 *
 *   AppList
 *   AppList Clock
 *   AppList MultiView SYS:Utilities/Clock.info
 *
 * m68k-amigaos-gcc -noixemul -IC -o AppList Examples/AppList.c C/appdb_client.c
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
 */
#include <dos/dos.h>
#include <dos/rdargs.h>

#include <proto/dos.h>
#include <proto/exec.h>

#include "appdb.h"

/**
 * @brief Print a list.
 * @param apps The applications.
 */
static void print(const AppList *apps)
{
    const AppEntry *e = apps->entry, *end = e + apps->count;

    for (; e < end; e++)
        Printf((STRPTR)"%-20s %-20s %s\n", (ULONG)e->id, (ULONG)e->name, (ULONG)e->command);
    Printf((STRPTR)"%ld applications\n\n", apps->count);
}

/** @brief Print the list and each new one until Ctrl-C or the end of AppDb. */
static void watch(void)
{
    LONG bit = AllocSignal(-1);
    const AppList *apps;

    if (bit < 0) return;
    /* each call gets the current list and subscribes to the next change */
    while ((apps = appdb_get(1UL << bit))) {
        print(apps);
        appdb_release(apps);
        if (Wait((1UL << bit) | SIGBREAKF_CTRL_C) & SIGBREAKF_CTRL_C) break;
    }
    /* before the signal is freed: AppDb must not use it any more */
    appdb_unsubscribe();
    FreeSignal(bit);
}

/**
 * @brief Program start.
 * @return A DOS return code.
 */
int main(void)
{
    LONG args[2] = { 0, 0 }, result = APPDB_OK;
    struct RDArgs *rda = ReadArgs((STRPTR)"NAME,FILES/M", args, NULL);
    const char *const *files = (const char *const *)args[1];
    ULONG count = 0;
    int i;

    if (!rda) {
        PrintFault(IoErr(), (STRPTR)"AppList");
        return RETURN_ERROR;
    }
    if (!appdb_running() && appdb_start()) {
        /* it needs a moment to read the files */
        for (i = 0; i < 50 && !appdb_running(); i++) Delay(TICKS_PER_SECOND / 10);
    }
    if (!appdb_running()) result = APPDB_NOTRUNNING;
    else if (args[0]) {
        while (files && files[count]) count++;
        result = appdb_open((const char *)args[0], files, count);     /* without files like appdb_launch() */
    } else {
        watch();
    }
    if (result == APPDB_NOTRUNNING) PutStr((STRPTR)"AppDb is not running.\n");
    if (result == APPDB_NOTFOUND) PutStr((STRPTR)"There is no such application.\n");
    FreeArgs(rda);
    return result == APPDB_OK ? RETURN_OK : RETURN_WARN;
}
