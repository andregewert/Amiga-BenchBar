/**
 * @file main.c
 * @brief AppScan: Shell command that looks for known programs and enters them
 *        into the start menu.
 *
 * The search itself, with the order of the drawers and the lists of known
 * programs, is described in progscan.h. DATABASE names other lists instead,
 * separated by commas, since ReadArgs() allows only one argument with several
 * values; the lines of the first one win.
 *
 * AppDb is not needed, it watches its drawer. Return codes: 0, 5 if a drawer
 * could not be read or after Ctrl-C, 10 for other errors.
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>

#include <proto/dos.h>
#include <proto/exec.h>

#include <string.h>

#include "deskfile.h"
#include "deskio.h"
#include "deskprog.h"
#include "known.h"
#include "locale.h"
#include "progscan.h"

#define APPNAME      "AppScan"              /**< name of the program */
#define VERSION_TEXT "0.1 (25.12.2026)"     /**< version for $VER */
#define TEMPLATE     "DRAWER/A/M,LIST/S,UNKNOWN/S,DATABASE/K"   /**< the arguments */

/** Stack of the program. */
unsigned long __stack = 8192;

/** Version string for the Version command. */
static const char verstag[] __attribute__((used)) = "$VER: " APPNAME " " VERSION_TEXT;

/** What to do with the programs. */
enum Mode {
    MODE_ENTER,     /**< enter the known ones */
    MODE_LIST,      /**< only show them */
    MODE_UNKNOWN    /**< print the unknown ones as lines for a list */
};

static ProgScan *scan;          /**< the search */
static char *buffer;            /**< for desktop files, two texts */
static int mode;                /**< enum Mode */
static LONG found;              /**< programs entered or shown */
static LONG present;            /**< known programs that had an entry */

/**
 * @brief Test for Ctrl-C.
 * @return TRUE if it was pressed; the signal stays set.
 */
static BOOL stopped(void)
{
    return (SetSignal(0, 0) & SIGBREAKF_CTRL_C) != 0;
}

/**
 * @brief Report a faulty line of a list, a ProgscanFaulty.
 * @param file Path of the list.
 * @param line Number of the line.
 * @param data Unused.
 */
static void print_faulty(const char *file, LONG line, void *data)
{
    Printf((STRPTR)S(MSG_FAULTY), (LONG)file, line);
    PutStr((STRPTR)"\n");
}

/**
 * @brief Read the lists of known programs.
 * @param files The only lists to read, separated by commas (modified); NULL for
 *              the usual ones.
 * @return FALSE if one is missing; the reason is already printed.
 */
static BOOL load_lists(char *files)
{
    const char *name;
    LONG error;

    if (files) {
        while (files) {
            char *file = files;

            if ((files = strchr(file, ','))) *files++ = 0;
            if (!*file || !(error = progscan_list(scan, file))) continue;
            PrintFault(error, (STRPTR)file);
            return FALSE;
        }
        return TRUE;
    }
    if (!(error = progscan_lists(scan, &name))) return TRUE;
    /* the unknown programs can be listed without it, too */
    if (error == ERROR_OBJECT_NOT_FOUND) {
        if (mode == MODE_UNKNOWN) return TRUE;
        name = S(MSG_NOLIST);
    }
    PrintFault(error, (STRPTR)name);
    return FALSE;
}

/**
 * @brief Enter or print a program, a ProgscanUse.
 * @param result An enum ProgscanResult.
 * @param path Its path.
 * @param name Its displayed name.
 * @param category An enum MainCategory.
 * @param data Unused.
 * @return FALSE after an error, which is already printed.
 */
static BOOL use_program(int result, const char *path, const char *name, int category, void *data)
{
    static char target[DESKPROG_PATH], file[DESKPROG_FILE], pattern[2 * DESKPROG_PATH];
    LONG error;

    switch (result) {
    case PROGSCAN_PRESENT:
        present++;
        break;
    case PROGSCAN_COPY:
        Printf((STRPTR)S(MSG_COPY), (LONG)path);
        PutStr((STRPTR)"\n");
        break;
    case PROGSCAN_UNKNOWN:
        /* lines for a list: a comment with the path, then the name */
        known_escape(name, pattern);
        Printf((STRPTR)"; %s\n%s;%s\n", (LONG)path, (LONG)pattern, (LONG)deskfile_category_name(category));
        break;
    case PROGSCAN_KNOWN:
        if (mode == MODE_ENTER) {
            strcpy(target, path);
            deskprog_use_sys(target);
            *file = 0;
            if ((error = deskprog_write(target, PROG_FILE, name, category, buffer, file))) {
                PrintFault(error, (STRPTR)path);
                return FALSE;
            }
        }
        Printf((STRPTR)"%s (%s): %s\n", (LONG)name, (LONG)deskfile_category_name(category), (LONG)path);
        found++;
        break;
    }
    return TRUE;
}

/**
 * @brief Search all drawers of the list and those in them.
 * @return A DOS return code.
 */
static int search(void)
{
    int rc = RETURN_OK, step = PROGSCAN_READ;
    LONG error;

    while (step != PROGSCAN_END && !stopped()) {
        step = progscan_step(scan, &error);
        if (error) PrintFault(error, (STRPTR)progscan_path(scan));
        if (step == PROGSCAN_FAILED) return RETURN_ERROR;
        if (step == PROGSCAN_SKIPPED) rc = RETURN_WARN;
    }
    return rc;
}

/**
 * @brief Do the work, with the memory at hand.
 * @param names The drawers to search, ends with NULL.
 * @param lists The only lists of known programs, separated by commas, or NULL.
 * @return A DOS return code.
 */
static int run(STRPTR *names, char *lists)
{
    BPTR drawer, old;
    LONG error;
    int rc;

    if (!load_lists(lists)) return RETURN_ERROR;
    for (; *names; names++) {
        if ((error = progscan_add(scan, (const char *)*names))) {
            PrintFault(error, *names);
            return RETURN_ERROR;
        }
    }
    /* the drawer is made only if something may be written */
    drawer = mode == MODE_ENTER ? deskprog_drawer(DESKPROG_DRAWER)
                                : Lock((STRPTR)DESKPROG_DRAWER, ACCESS_READ);
    if (!drawer) {
        if ((error = IoErr()) == ERROR_OBJECT_NOT_FOUND && mode != MODE_ENTER) return search();
        PrintFault(error, (STRPTR)DESKPROG_DRAWER);
        return RETURN_ERROR;
    }
    old = CurrentDir(drawer);
    if ((error = progscan_entries(scan, buffer))) PrintFault(error, (STRPTR)DESKPROG_DRAWER);
    rc = error ? RETURN_ERROR : search();
    CurrentDir(old);
    UnLock(drawer);
    return rc;
}

/**
 * @brief Print a line of the result.
 * @param message Number of the message.
 * @param number The number in it.
 */
static void print_count(LONG message, LONG number)
{
    Printf((STRPTR)S(message), number);
    PutStr((STRPTR)"\n");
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
    enum { A_DRAWER, A_LIST, A_UNKNOWN, A_DATABASE, A_COUNT };
    LONG args[A_COUNT] = { 0 };
    struct RDArgs *rda;
    int rc = RETURN_ERROR;

    if (argc == 0) return RETURN_FAIL;
    if (!(rda = ReadArgs((STRPTR)TEMPLATE, args, NULL))) {
        PrintFault(IoErr(), (STRPTR)APPNAME);
        return RETURN_ERROR;
    }
    if (args[A_LIST] && args[A_UNKNOWN]) {
        PrintFault(ERROR_TOO_MANY_ARGS, (STRPTR)APPNAME);
        FreeArgs(rda);
        return RETURN_ERROR;
    }
    mode = args[A_UNKNOWN] ? MODE_UNKNOWN : args[A_LIST] ? MODE_LIST : MODE_ENTER;

    locale_open();
    scan = progscan_new(mode == MODE_UNKNOWN, use_program, print_faulty, NULL);
    buffer = AllocVec(2 * (DESKIO_MAX + 1), MEMF_ANY);
    if (scan && buffer) {
        rc = run((STRPTR *)args[A_DRAWER], (char *)args[A_DATABASE]);
        if (rc != RETURN_ERROR && mode != MODE_UNKNOWN) {
            print_count(mode == MODE_LIST ? MSG_POSSIBLE : MSG_ENTERED, found);
            print_count(MSG_PRESENT, present);
        }
        if (stopped()) {
            PrintFault(ERROR_BREAK, NULL);
            if (rc == RETURN_OK) rc = RETURN_WARN;
        }
    } else {
        PrintFault(ERROR_NO_FREE_STORE, (STRPTR)APPNAME);
    }
    progscan_free(scan);
    if (buffer) FreeVec(buffer);
    locale_close();
    FreeArgs(rda);
    return rc;
}
