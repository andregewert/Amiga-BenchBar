/**
 * @file main.c
 * @brief AppRun: Shell command that lists and starts the applications of AppDb
 *        and registers new ones.
 *
 * To register a program AppDb is not needed: it watches its drawer. Otherwise it
 * starts AppDb if it is not running. The return codes are those of the ARexx
 * port: 0, 5 if there is no such application or it is registered already, 10 for all other errors.
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dosextens.h>

#include <proto/dos.h>
#include <proto/exec.h>

#include <string.h>

#include "appdb.h"
#include "deskfile.h"
#include "deskio.h"
#include "deskprog.h"
#include "locale.h"
#include "lookup.h"

#define APPNAME      "AppRun"               /**< name of the program */
#define VERSION_TEXT "0.1 (25.12.2026)"     /**< version for $VER */
/** The arguments. */
#define TEMPLATE     "NAME,LIST/S,CATEGORY/K,FULL/S,RESCAN/S,NOSTART/S,REGISTER/K,REPLACE/S"
#define NAME_SIZE    100                    /**< longest name of a program, with NUL */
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
 * @brief Print a message with a text in it.
 * @param message Number of the message.
 * @param text The text.
 */
static void print_message(LONG message, const char *text)
{
    Printf((STRPTR)S(message), (LONG)text);
    PutStr((STRPTR)"\n");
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
        print_message(MSG_NOTFOUND, name);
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
 * @brief Write the desktop file of a program, in the current directory.
 * @param path The program.
 * @param kind Its enum ProgramKind.
 * @param name Its name.
 * @param category Its enum MainCategory.
 * @param replace Whether to make the file anew if there is one.
 * @return A DOS return code.
 */
static int write_entry(const char *path, int kind, const char *name, int category, BOOL replace)
{
    char *text = AllocVec(2 * (DESKIO_MAX + 1), MEMF_ANY), *spare = text + DESKIO_MAX + 1;
    static char file[DESKPROG_FILE];
    LONG error = ERROR_NO_FREE_STORE;
    int rc = RETURN_ERROR;

    if (!text) {
        PrintFault(error, (STRPTR)APPNAME);
        return rc;
    }
    if (!(error = deskprog_find(path, text, file))) {
        if (*file && !replace) {
            print_message(MSG_REGISTERED, file);
            rc = RETURN_WARN;
        } else if (!*file && !deskprog_new_name(name, file)) {
            error = IoErr();
        } else if (!deskfile_make(name, path, category, kind == PROG_PROJECT, text, spare, DESKIO_MAX + 1)) {
            error = ERROR_LINE_TOO_LONG;
        } else if (!(error = deskio_save(file, text))) {
            print_message(MSG_WRITTEN, file);
            rc = RETURN_OK;
        }
    }
    if (error) PrintFault(error, (STRPTR)APPNAME);
    FreeVec(text);
    return rc;
}

/**
 * @brief Register a program.
 * @param given Its path as the user has typed it.
 * @param name Its name, NULL for that of the file.
 * @param category Name of the category or NULL.
 * @param replace Whether to make the entry anew if there is one.
 * @return A DOS return code.
 */
static int enter(const char *given, const char *name, const char *category, BOOL replace)
{
    static char path[DESKPROG_PATH];
    int number = category ? deskfile_find_category(category) : MAIN_OTHER, kind, rc = RETURN_ERROR, i;
    BPTR lock, old;

    if (number < 0) {
        print_message(MSG_NOCATEGORY, category);
        for (i = 0; i < MAIN_COUNT; i++) Printf((STRPTR)"    %s\n", (LONG)deskfile_category_name(i));
        return rc;
    }
    if (!(lock = Lock((STRPTR)given, ACCESS_READ))) {
        PrintFault(IoErr(), (STRPTR)given);
        return rc;
    }
    if (!NameFromLock(lock, (STRPTR)path, sizeof path)) {
        PrintFault(IoErr(), (STRPTR)given);
        UnLock(lock);
        return rc;
    }
    UnLock(lock);
    kind = deskprog_kind(path);
    if (kind == PROG_NONE || (kind == PROG_PROJECT && !deskprog_has_icon(path))) {
        print_message(MSG_NOPROGRAM, given);
        return rc;
    }
    deskprog_use_sys(path);
    if (!name || !*name) name = (const char *)FilePart((STRPTR)path);
    if (strlen(name) >= NAME_SIZE) {
        PrintFault(ERROR_LINE_TOO_LONG, (STRPTR)APPNAME);
        return rc;
    }
    if (!(lock = deskprog_drawer(DESKPROG_DRAWER))) {
        PrintFault(IoErr(), (STRPTR)DESKPROG_DRAWER);
        return rc;
    }
    old = CurrentDir(lock);
    rc = write_entry(path, kind, name, number, replace);
    CurrentDir(old);
    UnLock(lock);
    return rc;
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
    enum { A_NAME, A_LIST, A_CATEGORY, A_FULL, A_RESCAN, A_NOSTART, A_REGISTER, A_REPLACE, A_COUNT };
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
    listing = args[A_LIST] || args[A_FULL] || (args[A_CATEGORY] && !args[A_REGISTER]);
    /* name and category belong to REGISTER if that is given */
    wanted = (args[A_NAME] && !args[A_REGISTER]) + (listing != 0) + (args[A_RESCAN] != 0) + (args[A_REGISTER] != 0);
    if (args[A_REPLACE] && !args[A_REGISTER]) wanted = 0;
    if (wanted != 1) {
        PrintFault(wanted ? ERROR_TOO_MANY_ARGS : ERROR_REQUIRED_ARG_MISSING, (STRPTR)APPNAME);
        FreeArgs(rda);
        return RETURN_ERROR;
    }

    locale_open();
    if (args[A_REGISTER]) {
        rc = enter((const char *)args[A_REGISTER], (const char *)args[A_NAME], (const char *)args[A_CATEGORY],
                   args[A_REPLACE] != 0);
    } else if ((list = get_list(!args[A_NOSTART], &started))) {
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
