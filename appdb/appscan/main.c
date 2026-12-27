/**
 * @file main.c
 * @brief AppScan: Shell command that looks for known programs and enters them
 *        into the start menu.
 *
 * The known programs come from two lists (known.h): KnownPrograms.user of the
 * user and KnownPrograms, which comes along. Each is looked for in the drawer of
 * AppScan first, then in S:. The user's lines come first, so they win. DATABASE
 * names other lists instead, separated by commas, since ReadArgs() allows only one
 * argument with several values; the lines of the first one win.
 *
 * The drawers are read level by level. So the program itself comes before copies of
 * it in drawers further down, and only the first one with a certain displayed
 * name is entered. A program needs an icon of its own: the drawers are only
 * searched for .info files, and only the files that belong to them are opened.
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
#include <dos/dosasl.h>
#include <dos/dosextens.h>

#include <proto/dos.h>
#include <proto/exec.h>

#include <string.h>

#include "deskfile.h"
#include "deskio.h"
#include "deskprog.h"
#include "desktop.h"
#include "known.h"
#include "locale.h"
#include "natsort.h"

#define APPNAME      "AppScan"              /**< name of the program */
#define VERSION_TEXT "0.1 (25.12.2026)"     /**< version for $VER */
#define TEMPLATE     "DRAWER/A/M,LIST/S,UNKNOWN/S,DATABASE/K"   /**< the arguments */
#define LIST_FILE    "KnownPrograms"        /**< the list that comes along */
#define USER_FILE    "KnownPrograms.user"   /**< the user's own list */
#define LIST_MAX     131072                 /**< largest list */
#define EXEC_SIZE    512                    /**< longest command, the limit of AppDb */

/** Stack of the program. */
unsigned long __stack = 8192;

/** Version string for the Version command. */
static const char verstag[] __attribute__((used)) = "$VER: " APPNAME " " VERSION_TEXT;

/** A line of a list of known programs. */
typedef struct Rule {
    struct Rule *next;      /**< the next one */
    Known known;            /**< the line */
    char tokens[1];         /**< its pattern from ParsePatternNoCase() */
} Rule;

/** A path or a name in a list. */
typedef struct Text {
    struct Text *next;      /**< the next one */
    char text[1];           /**< the string */
} Text;

/** What to do with the programs. */
enum Mode {
    MODE_ENTER,     /**< enter the known ones */
    MODE_LIST,      /**< only show them */
    MODE_UNKNOWN    /**< print the unknown ones as lines for a list */
};

static APTR pool;               /**< memory of all lists but the drawers */
static Rule *rules;             /**< the known programs */
static Rule **last_rule = &rules;   /**< where the next one goes */
static Text *entered;           /**< paths of the programs that have an entry */
static Text *taken;             /**< displayed names of these; #MODE_UNKNOWN: names printed */
static Text *drawers;           /**< the drawers still to read, each from AllocVec() */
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
 * @brief Add a string to a list in the pool.
 * @param first The list.
 * @param text The string.
 * @return FALSE if there is no memory.
 */
static BOOL add_text(Text **first, const char *text)
{
    Text *t = AllocPooled(pool, sizeof *t + strlen(text));

    if (!t) return FALSE;
    strcpy(t->text, text);
    t->next = *first;
    *first = t;
    return TRUE;
}

/**
 * @brief Look for a string in a list, without regard to case.
 * @param t The list.
 * @param text The string.
 * @return TRUE if it is there.
 */
static BOOL has_text(const Text *t, const char *text)
{
    while (t && latin1_icmp(t->text, text)) t = t->next;
    return t != NULL;
}

/**
 * @brief Insert a string into a sorted list of its own memory.
 * @param first The list.
 * @param text The string.
 * @return FALSE if there is no memory.
 */
static BOOL insert_text(Text **first, const char *text)
{
    Text *t = AllocVec(sizeof *t + strlen(text), MEMF_ANY);

    if (!t) return FALSE;
    strcpy(t->text, text);
    while (*first && natural_compare((*first)->text, text) <= 0) first = &(*first)->next;
    t->next = *first;
    *first = t;
    return TRUE;
}

/**
 * @brief Take the first string out of a list made by insert_text().
 * @param first The list.
 * @return The string, to be freed with FreeVec(), or NULL.
 */
static Text *take_text(Text **first)
{
    Text *t = *first;

    if (t) *first = t->next;
    return t;
}

/**
 * @brief Read the lines of a list of known programs.
 *
 * Faulty lines are reported and left out.
 *
 * @param file Its path.
 * @param text Its text, stays in use.
 * @return FALSE if there is no memory.
 */
static BOOL parse_list(const char *file, char *text)
{
    LONG number = 0;

    while (*text) {
        char *end = text + strcspn(text, "\n"), *next = *end ? end + 1 : end;
        Rule *r = NULL;
        Known k;
        LONG size = 0;
        int type;

        *end = 0;
        number++;
        type = known_parse(text, &k);
        text = next;
        if (type == KNOWN_BLANK) continue;
        if (type == KNOWN_OK) {
            size = 2 * strlen(k.pattern) + 2;
            if (!(r = AllocPooled(pool, sizeof *r + size))) return FALSE;
            if (ParsePatternNoCase((STRPTR)k.pattern, (STRPTR)r->tokens, size) < 0) type = KNOWN_FAULTY;
        }
        if (type == KNOWN_FAULTY) {
            Printf((STRPTR)S(MSG_FAULTY), (LONG)file, number);
            PutStr((STRPTR)"\n");
            continue;
        }
        r->known = k;
        r->next = NULL;
        *last_rule = r;
        last_rule = &r->next;
    }
    return TRUE;
}

/**
 * @brief Read a file with known programs.
 * @param file Its path.
 * @return 0 or the DOS error code.
 */
static LONG load_list(const char *file)
{
    BPTR fh = Open((STRPTR)file, MODE_OLDFILE);
    LONG size = 0, error = 0;
    char *text = NULL;

    if (!fh) return IoErr();
    if (Seek(fh, 0, OFFSET_END) < 0 || (size = Seek(fh, 0, OFFSET_BEGINNING)) < 0) error = IoErr();
    else if (size > LIST_MAX) error = ERROR_OBJECT_TOO_LARGE;
    else if (!(text = AllocPooled(pool, size + 1))) error = ERROR_NO_FREE_STORE;
    else if (Read(fh, text, size) != size) error = IoErr() ? IoErr() : ERROR_SEEK_ERROR;
    Close(fh);
    if (error) return error;
    text[size] = 0;
    return parse_list(file, text) ? 0 : ERROR_NO_FREE_STORE;
}

/**
 * @brief Read a list from the drawer of AppScan or, if it is not there, from S:.
 * @param name Its name.
 * @return 0 or the DOS error code.
 */
static LONG find_list(const char *name)
{
    char path[40];
    LONG error;

    strcpy(path, "PROGDIR:");
    strcat(path, name);
    if ((error = load_list(path)) != ERROR_OBJECT_NOT_FOUND) return error;
    strcpy(path, "S:");
    strcat(path, name);
    return load_list(path);
}

/**
 * @brief Read the lists of known programs.
 * @param files The only lists to read, separated by commas (modified); NULL for
 *              the usual ones.
 * @return FALSE if one is missing; the reason is already printed.
 */
static BOOL load_lists(char *files)
{
    LONG error;

    if (files) {
        while (files) {
            char *file = files;

            if ((files = strchr(file, ','))) *files++ = 0;
            if (!*file || !(error = load_list(file))) continue;
            PrintFault(error, (STRPTR)file);
            return FALSE;
        }
        return TRUE;
    }
    if ((error = find_list(USER_FILE)) && error != ERROR_OBJECT_NOT_FOUND) {
        PrintFault(error, (STRPTR)USER_FILE);
        return FALSE;
    }
    if (!(error = find_list(LIST_FILE))) return TRUE;
    /* the unknown programs can be listed without it, too */
    if (error == ERROR_OBJECT_NOT_FOUND && (rules || mode == MODE_UNKNOWN)) return TRUE;
    PrintFault(error, (STRPTR)S(MSG_NOLIST));
    return FALSE;
}

/**
 * @brief Look for a program in the lists.
 * @param path Its path.
 * @return Its line or NULL.
 */
static const Rule *find_rule(const char *path)
{
    const Rule *r;

    for (r = rules; r; r = r->next) {
        const char *tail = known_tail(path, r->known.depth);

        if (tail && MatchPatternNoCase((STRPTR)r->tokens, (STRPTR)tail)) break;
    }
    return r;
}

/**
 * @brief The displayed name of a known program.
 * @param r Its line.
 * @param path Its path.
 * @return The name.
 */
static const char *rule_name(const Rule *r, const char *path)
{
    return *r->known.name ? r->known.name : (const char *)FilePart((STRPTR)path);
}

/**
 * @brief The complete path of a file, spelled as on the disk.
 * @param path Some path of it.
 * @param[out] full The complete one, DESKPROG_PATH bytes.
 * @return FALSE if there is no such file, see IoErr().
 */
static BOOL full_path(const char *path, char *full)
{
    BPTR lock = Lock((STRPTR)path, ACCESS_READ);
    BOOL ok;
    LONG error;

    if (!lock) return FALSE;
    ok = NameFromLock(lock, (STRPTR)full, DESKPROG_PATH) != 0;
    error = IoErr();
    UnLock(lock);
    SetIoErr(error);
    return ok;
}

/**
 * @brief Note the program of a desktop file, a DeskprogUse.
 * @param file Name of the desktop file.
 * @param text Its text.
 * @param data Set to TRUE if there is no memory, a BOOL.
 * @return FALSE to stop.
 */
static BOOL note_entry(const char *file, const char *text, void *data)
{
    static char value[EXEC_SIZE], program[EXEC_SIZE], command[EXEC_SIZE], path[DESKPROG_PATH];
    const Rule *r;
    int nargs;

    deskfile_get(text, "Exec", value, sizeof value);
    if (desktop_exec(value, "", program, command, EXEC_SIZE, &nargs) != DESKTOP_OK ||
        !strpbrk(program, ":/") || !full_path(program, path))
        return !stopped();
    if (!add_text(&entered, path) ||
        (mode != MODE_UNKNOWN && (r = find_rule(path)) && !add_text(&taken, rule_name(r, path)))) {
        *(BOOL *)data = TRUE;
        return FALSE;
    }
    return !stopped();
}

/**
 * @brief Print an unknown program as lines for a list: a comment with its path,
 *        then its name.
 * @param path Its path.
 * @return 0 or the DOS error code.
 */
static LONG print_unknown(const char *path)
{
    static char pattern[2 * DESKPROG_PATH];
    const char *name = (const char *)FilePart((STRPTR)path);

    if (has_text(taken, name)) return 0;
    known_escape(name, pattern);
    Printf((STRPTR)"; %s\n%s;%s\n", (LONG)path, (LONG)pattern, (LONG)deskfile_category_name(MAIN_OTHER));
    return add_text(&taken, name) ? 0 : ERROR_NO_FREE_STORE;
}

/**
 * @brief Handle a file with an icon.
 * @param given Its path.
 * @return 0 or the DOS error code; files that do not count are no error.
 */
static LONG use_file(const char *given)
{
    static char path[DESKPROG_PATH], file[DESKPROG_FILE];
    const Rule *r = find_rule(given);
    const char *name;
    LONG error;

    /* most files drop out here, without asking the disk */
    if (mode == MODE_UNKNOWN ? r != NULL : !r || r->known.category == KNOWN_IGNORE) return 0;
    if (deskprog_kind(given) != PROG_FILE || !full_path(given, path)) return 0;
    if (has_text(entered, path)) {
        present++;
        return 0;
    }
    if (mode == MODE_UNKNOWN) return print_unknown(path);

    name = rule_name(r, path);
    if (has_text(taken, name)) {
        Printf((STRPTR)S(MSG_COPY), (LONG)path);
        PutStr((STRPTR)"\n");
        return 0;
    }
    if (!add_text(&entered, path) || !add_text(&taken, name)) return ERROR_NO_FREE_STORE;
    if (mode == MODE_ENTER) {
        static char target[DESKPROG_PATH];

        strcpy(target, path);
        deskprog_use_sys(target);
        *file = 0;
        if ((error = deskprog_write(target, PROG_FILE, name, r->known.category, buffer, file))) return error;
    }
    Printf((STRPTR)"%s (%s): %s\n", (LONG)name, (LONG)deskfile_category_name(r->known.category), (LONG)path);
    found++;
    return 0;
}

/**
 * @brief Collect the icons and drawers in a drawer.
 * @param path Its path.
 * @param[out] icons Paths of the files that have an icon, sorted.
 * @param[out] subs Paths of the drawers in it, sorted.
 * @return 0 or the DOS error code; the lists are valid in any case.
 */
static LONG read_drawer(const char *path, Text **icons, Text **subs)
{
    static char full[DESKPROG_PATH];
    struct FileInfoBlock *fib = AllocDosObject(DOS_FIB, NULL);
    BPTR lock = Lock((STRPTR)path, ACCESS_READ);
    LONG error = 0;

    if (!lock) error = IoErr();
    else if (!fib) error = ERROR_NO_FREE_STORE;
    else if (!Examine(lock, fib)) error = IoErr();
    else if (fib->fib_DirEntryType < 0) error = ERROR_OBJECT_WRONG_TYPE;
    while (!error && !stopped()) {
        char *name = (char *)fib->fib_FileName;
        Text **list = NULL;
        size_t len;

        if (!ExNext(lock, fib)) {
            if (IoErr() != ERROR_NO_MORE_ENTRIES) error = IoErr();
            break;
        }
        len = strlen(name);
        strcpy(full, path);
        /* links to drawers are left out: they could lead round in circles */
        if (fib->fib_DirEntryType == ST_USERDIR) {
            if (latin1_icmp(name, "Trashcan")) list = subs;
        } else if (fib->fib_DirEntryType < 0 && len > 5 && !latin1_icmp(name + len - 5, ".info")) {
            list = icons;
        }
        if (!list) continue;
        /* what is too long for a desktop file is too long here */
        if (!AddPart((STRPTR)full, (STRPTR)name, sizeof full)) continue;
        if (list == icons) full[strlen(full) - 5] = 0;
        if (!insert_text(list, full)) error = ERROR_NO_FREE_STORE;
    }
    if (lock) UnLock(lock);
    if (fib) FreeDosObject(DOS_FIB, fib);
    return error;
}

/**
 * @brief Search all drawers of the list and those in them.
 * @return A DOS return code.
 */
static int search(void)
{
    int rc = RETURN_OK;
    Text *t, *icons, *subs, **end;
    LONG error;

    while (!stopped() && (t = take_text(&drawers))) {
        icons = subs = NULL;
        if ((error = read_drawer(t->text, &icons, &subs))) {
            PrintFault(error, (STRPTR)t->text);
            rc = RETURN_WARN;
        }
        FreeVec(t);
        /* to the end of the list: level by level */
        for (end = &drawers; *end; end = &(*end)->next) ;
        *end = subs;
        error = 0;
        while ((t = take_text(&icons))) {
            if (!error && !stopped() && (error = use_file(t->text))) PrintFault(error, (STRPTR)t->text);
            FreeVec(t);
        }
        if (error) return RETURN_ERROR;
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
    static char path[DESKPROG_PATH];
    BPTR drawer, old;
    BOOL failed = FALSE;
    Text **end = &drawers;
    LONG error;
    int rc;

    if (!load_lists(lists)) return RETURN_ERROR;
    for (; *names; names++) {
        if (!full_path((const char *)*names, path)) {
            PrintFault(IoErr(), *names);
            return RETURN_ERROR;
        }
        if (!insert_text(end, path)) {
            PrintFault(ERROR_NO_FREE_STORE, (STRPTR)APPNAME);
            return RETURN_ERROR;
        }
        end = &(*end)->next;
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
    if (!(error = deskprog_scan(buffer, note_entry, &failed)) && failed) error = ERROR_NO_FREE_STORE;
    if (error) PrintFault(error, (STRPTR)DESKPROG_DRAWER);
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
    struct Process *self = (struct Process *)FindTask(NULL);
    APTR old_window = self->pr_WindowPtr;
    struct RDArgs *rda;
    Text *t;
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
    pool = CreatePool(MEMF_ANY, 8192, 4096);
    buffer = AllocVec(2 * (DESKIO_MAX + 1), MEMF_ANY);
    if (pool && buffer) {
        /* no requesters for volumes that are not there */
        self->pr_WindowPtr = (APTR)-1;
        rc = run((STRPTR *)args[A_DRAWER], (char *)args[A_DATABASE]);
        self->pr_WindowPtr = old_window;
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
    while ((t = take_text(&drawers))) FreeVec(t);
    if (buffer) FreeVec(buffer);
    if (pool) DeletePool(pool);
    locale_close();
    FreeArgs(rda);
    return rc;
}
