/**
 * @file main.c
 * @brief AppRun: Shell command that lists and starts the applications of AppDb.
 *
 * Starts AppDb if it is not running. The return codes are those of the ARexx
 * port: 0, 5 if there is no such application, 10 for all other errors.
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
 */
#include <exec/types.h>
#include <dos/dos.h>
#include <dos/dosextens.h>

#include <proto/dos.h>
#include <proto/exec.h>

#include <string.h>

#include "appdb.h"
#include "locale.h"
#include "lookup.h"

#define APPNAME      "AppRun"               /**< name of the program */
#define VERSION_TEXT "0.1 (25.12.2026)"     /**< version for $VER */
#define TEMPLATE     "NAME,LIST/S,CATEGORY/K,FULL/S,RESCAN/S,NOSTART/S" /**< the arguments */
#define START_TRIES  100                    /**< how often to look for the started AppDb */
#define START_TICKS  10                     /**< pause between two looks (1/50 s) */

/** Stack of the program. */
unsigned long __stack = 8192;

/** Version string for the Version command. */
static const char verstag[] __attribute__((used)) = "$VER: " APPNAME " " VERSION_TEXT;

/**
 * @brief Test for Ctrl-C.
 * @return TRUE if it was pressed; the message is already printed.
 */
static BOOL stopped(void)
{
    if (!CheckSignal(SIGBREAKF_CTRL_C)) return FALSE;
    PrintFault(ERROR_BREAK, NULL);
    return TRUE;
}

/**
 * @brief Start AppDb.
 *
 * It inherits the current directory and stays there, so it gets SYS: instead
 * of a drawer or disk the user may want to remove later.
 *
 * @return FALSE if the program was not found.
 */
static BOOL start_server(void)
{
    BPTR lock = Lock((STRPTR)"SYS:", ACCESS_READ), old = 0;
    BOOL ok;

    if (lock) old = CurrentDir(lock);
    ok = appdb_start();
    if (lock) {
        CurrentDir(old);
        UnLock(lock);
    }
    return ok;
}

/**
 * @brief Get the list, start AppDb for it if necessary.
 * @param start Whether AppDb may be started.
 * @param[out] started Whether that was done.
 * @return The list or NULL; the reason is already printed.
 */
static const AppList *get_list(BOOL start, BOOL *started)
{
    const AppList *list = appdb_get(0);
    int i;

    *started = FALSE;
    if (list) return list;
    if (start && !appdb_running() && start_server()) {
        *started = TRUE;
        for (i = 0; i < START_TRIES; i++) {
            Delay(START_TICKS);
            if ((list = appdb_get(0))) return list;
            if (stopped()) return NULL;
        }
    }
    Printf((STRPTR)"%s\n", (LONG)S(MSG_NOTRUNNING));
    return NULL;
}

/**
 * @brief Print a detail of an application, if there is one.
 * @param label Number of its label.
 * @param text The text or NULL.
 */
static void print_detail(LONG label, const char *text)
{
    if (text && *text) Printf((STRPTR)"    %s %s\n", (LONG)S(label), (LONG)text);
}

/**
 * @brief Print the applications.
 * @param list The list.
 * @param category Only those of this category, NULL for all.
 * @param full Whether to print the details, too.
 * @return A DOS return code.
 */
static int print_list(const AppList *list, const char *category, BOOL full)
{
    BPTR out = Output();
    size_t width = 0, len;
    BOOL any = FALSE;
    ULONG i;

    for (i = 0; i < list->count; i++) {
        if (category && !lookup_category(&list->entry[i], category)) continue;
        if ((len = strlen(list->entry[i].id)) > width) width = len;
    }
    for (i = 0; i < list->count; i++) {
        const AppEntry *app = &list->entry[i];

        if (category && !lookup_category(app, category)) continue;
        if (stopped()) return RETURN_WARN;
        any = TRUE;
        PutStr((STRPTR)app->id);
        for (len = strlen(app->id); len < width + 2; len++) FPutC(out, ' ');
        Printf((STRPTR)"%s\n", (LONG)app->name);
        if (!full) continue;
        print_detail(MSG_PROGRAM, app->program);
        print_detail(MSG_CATEGORIES, app->categories);
        print_detail(MSG_COMMENT, app->comment);
    }
    return any ? RETURN_OK : RETURN_WARN;
}

/**
 * @brief Start an application.
 * @param list The list.
 * @param name Name of its desktop file or its name in the user's language.
 * @return A DOS return code.
 */
static int launch(const AppList *list, const char *name)
{
    const AppEntry *app = lookup_name(list, name);
    LONG result = app ? appdb_launch(app->id) : APPDB_NOTFOUND;

    switch (result) {
    case APPDB_OK:
        return RETURN_OK;
    case APPDB_NOTFOUND:
        Printf((STRPTR)S(MSG_NOTFOUND), (LONG)name);
        PutStr((STRPTR)"\n");
        return RETURN_WARN;
    case APPDB_NOTRUNNING:
        Printf((STRPTR)"%s\n", (LONG)S(MSG_NOTRUNNING));
        return RETURN_ERROR;
    default:
        PrintFault(ERROR_NO_FREE_STORE, (STRPTR)APPNAME);
        return RETURN_ERROR;
    }
}

/**
 * @brief Program start, only from the Shell.
 * @param argc Number of arguments, 0 when started from the Workbench.
 * @param argv Unused, the arguments are read with ReadArgs().
 * @return A DOS return code.
 */
int main(int argc, char **argv)
{
    /** The arguments, in the order of the template. */
    enum { A_NAME, A_LIST, A_CATEGORY, A_FULL, A_RESCAN, A_NOSTART, A_COUNT };
    LONG args[A_COUNT] = { 0 };
    struct RDArgs *rda;
    const AppList *list;
    BOOL listing, started;
    int rc = RETURN_ERROR, wanted;

    if (argc == 0) return RETURN_FAIL;
    if (!(rda = ReadArgs((STRPTR)TEMPLATE, args, NULL))) {
        PrintFault(IoErr(), (STRPTR)APPNAME);
        return RETURN_ERROR;
    }
    listing = args[A_LIST] || args[A_CATEGORY] || args[A_FULL];
    wanted = (args[A_NAME] != 0) + (listing != 0) + (args[A_RESCAN] != 0);
    if (wanted != 1) {
        PrintFault(wanted ? ERROR_TOO_MANY_ARGS : ERROR_REQUIRED_ARG_MISSING, (STRPTR)APPNAME);
        FreeArgs(rda);
        return RETURN_ERROR;
    }

    locale_open();
    if ((list = get_list(!args[A_NOSTART], &started))) {
        if (listing) {
            rc = print_list(list, (const char *)args[A_CATEGORY], args[A_FULL] != 0);
        } else if (args[A_NAME]) {
            rc = launch(list, (const char *)args[A_NAME]);
        } else {
            /* a new AppDb has just read the drawer */
            rc = started || appdb_rescan() == APPDB_OK ? RETURN_OK : RETURN_ERROR;
        }
        appdb_release(list);
    }
    locale_close();
    FreeArgs(rda);
    return rc;
}
