/**
 * @file progscan.c
 * @brief Searches drawers for known programs that can get an entry.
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
#include "deskprog.h"
#include "desktop.h"
#include "known.h"
#include "natsort.h"
#include "progscan.h"

#define LIST_FILE    "KnownPrograms"        /**< the list that comes along */
#define USER_FILE    "KnownPrograms.user"   /**< the user's own list */
#define LIST_MAX     131072                 /**< largest list */
#define EXEC_SIZE    512                    /**< longest command, the limit of AppDb */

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

/** A search. */
struct ProgScan {
    APTR pool;              /**< memory of all lists but the drawers */
    Rule *rules;            /**< the known programs */
    Rule **last_rule;       /**< where the next one goes */
    Text *entered;          /**< paths of the programs that have an entry or were found */
    Text *taken;            /**< displayed names of these; unknown programs: names reported */
    Text *drawers;          /**< the drawers still to read, each from AllocVec() */
    BOOL unknown;           /**< whether the unknown programs are wanted */
    BOOL no_memory;         /**< whether note_entry() ran out of memory */
    ProgscanUse use;        /**< gets the programs */
    ProgscanFaulty faulty;  /**< gets the faulty lines */
    void *data;             /**< passed on to both */
    char path[DESKPROG_PATH];   /**< the drawer in work */
};

/**
 * @brief Test for Ctrl-C.
 * @return TRUE if it was pressed; the signal stays set.
 */
static BOOL stopped(void)
{
    return (SetSignal(0, 0) & SIGBREAKF_CTRL_C) != 0;
}

/**
 * @brief Switch off requesters for volumes that are not there.
 * @param window The value for pr_WindowPtr.
 * @return The old one.
 */
static APTR set_requesters(APTR window)
{
    struct Process *self = (struct Process *)FindTask(NULL);
    APTR old = self->pr_WindowPtr;

    self->pr_WindowPtr = window;
    return old;
}

/**
 * @brief Add a string to a list in the pool.
 * @param s The search.
 * @param first The list.
 * @param text The string.
 * @return FALSE if there is no memory.
 */
static BOOL add_text(ProgScan *s, Text **first, const char *text)
{
    Text *t = AllocPooled(s->pool, sizeof *t + strlen(text));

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

ProgScan *progscan_new(BOOL unknown, ProgscanUse use, ProgscanFaulty faulty, void *data)
{
    ProgScan *s = AllocVec(sizeof *s, MEMF_ANY | MEMF_CLEAR);

    if (!s) return NULL;
    if (!(s->pool = CreatePool(MEMF_ANY, 8192, 4096))) {
        FreeVec(s);
        return NULL;
    }
    s->last_rule = &s->rules;
    s->unknown = unknown;
    s->use = use;
    s->faulty = faulty;
    s->data = data;
    return s;
}

void progscan_free(ProgScan *s)
{
    Text *t;

    if (!s) return;
    while ((t = take_text(&s->drawers))) FreeVec(t);
    DeletePool(s->pool);
    FreeVec(s);
}

/**
 * @brief Read the lines of a list of known programs.
 * @param s The search.
 * @param file Its path.
 * @param text Its text, stays in use.
 * @return FALSE if there is no memory.
 */
static BOOL parse_list(ProgScan *s, const char *file, char *text)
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
            if (!(r = AllocPooled(s->pool, sizeof *r + size))) return FALSE;
            if (ParsePatternNoCase((STRPTR)k.pattern, (STRPTR)r->tokens, size) < 0) type = KNOWN_FAULTY;
        }
        if (type == KNOWN_FAULTY) {
            if (s->faulty) s->faulty(file, number, s->data);
            continue;
        }
        r->known = k;
        r->next = NULL;
        *s->last_rule = r;
        s->last_rule = &r->next;
    }
    return TRUE;
}

LONG progscan_list(ProgScan *s, const char *file)
{
    BPTR fh = Open((STRPTR)file, MODE_OLDFILE);
    LONG size = 0, error = 0;
    char *text = NULL;

    if (!fh) return IoErr();
    if (Seek(fh, 0, OFFSET_END) < 0 || (size = Seek(fh, 0, OFFSET_BEGINNING)) < 0) error = IoErr();
    else if (size > LIST_MAX) error = ERROR_OBJECT_TOO_LARGE;
    else if (!(text = AllocPooled(s->pool, size + 1))) error = ERROR_NO_FREE_STORE;
    else if (Read(fh, text, size) != size) error = IoErr() ? IoErr() : ERROR_SEEK_ERROR;
    Close(fh);
    if (error) return error;
    text[size] = 0;
    return parse_list(s, file, text) ? 0 : ERROR_NO_FREE_STORE;
}

/**
 * @brief Read a list from the drawer of the program or, if it is not there, from S:.
 * @param s The search.
 * @param name Its name.
 * @return 0 or the DOS error code.
 */
static LONG find_list(ProgScan *s, const char *name)
{
    char path[40];
    LONG error;

    strcpy(path, "PROGDIR:");
    strcat(path, name);
    if ((error = progscan_list(s, path)) != ERROR_OBJECT_NOT_FOUND) return error;
    strcpy(path, "S:");
    strcat(path, name);
    return progscan_list(s, path);
}

LONG progscan_lists(ProgScan *s, const char **file)
{
    LONG error;

    *file = USER_FILE;
    if ((error = find_list(s, USER_FILE)) && error != ERROR_OBJECT_NOT_FOUND) return error;
    *file = LIST_FILE;
    error = find_list(s, LIST_FILE);
    return error == ERROR_OBJECT_NOT_FOUND && s->rules ? 0 : error;
}

/**
 * @brief Look for a program in the lists.
 * @param s The search.
 * @param path Its path.
 * @return Its line or NULL.
 */
static const Rule *find_rule(const ProgScan *s, const char *path)
{
    const Rule *r;

    for (r = s->rules; r; r = r->next) {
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
 * @brief Note the program of a desktop file, a DeskprogUse.
 * @param file Name of the desktop file.
 * @param text Its text.
 * @param data The search.
 * @return FALSE to stop.
 */
static BOOL note_entry(const char *file, const char *text, void *data)
{
    static char value[EXEC_SIZE], program[EXEC_SIZE], command[EXEC_SIZE], path[DESKPROG_PATH];
    ProgScan *s = data;
    const Rule *r;
    int nargs;

    deskfile_get(text, "Exec", value, sizeof value);
    if (desktop_exec(value, "", program, command, EXEC_SIZE, &nargs) != DESKTOP_OK ||
        !strpbrk(program, ":/") || !deskprog_full_path(program, path))
        return !stopped();
    if (!add_text(s, &s->entered, path) ||
        (!s->unknown && (r = find_rule(s, path)) && !add_text(s, &s->taken, rule_name(r, path)))) {
        s->no_memory = TRUE;
        return FALSE;
    }
    return !stopped();
}

LONG progscan_entries(ProgScan *s, char *text)
{
    LONG error = deskprog_scan(text, note_entry, s);

    return !error && s->no_memory ? ERROR_NO_FREE_STORE : error;
}

LONG progscan_add(ProgScan *s, const char *path)
{
    static char full[DESKPROG_PATH];
    APTR old = set_requesters((APTR)-1);
    Text **end;
    LONG error = 0;

    if (!deskprog_full_path(path, full)) error = IoErr();
    set_requesters(old);
    if (error) return error;
    for (end = &s->drawers; *end; end = &(*end)->next) ;
    return insert_text(end, full) ? 0 : ERROR_NO_FREE_STORE;
}

const char *progscan_path(const ProgScan *s)
{
    return s->path;
}

/**
 * @brief Report a program.
 * @param s The search.
 * @param result An enum ProgscanResult.
 * @param path Its path.
 * @param name Its displayed name.
 * @param category An enum MainCategory.
 * @return FALSE to stop.
 */
static BOOL report(const ProgScan *s, int result, const char *path, const char *name, int category)
{
    return s->use(result, path, name, category, s->data);
}

/**
 * @brief Handle a file with an icon.
 * @param s The search.
 * @param given Its path.
 * @param[out] error ERROR_NO_FREE_STORE if there is no memory.
 * @return FALSE to stop.
 */
static BOOL use_file(ProgScan *s, const char *given, LONG *error)
{
    static char path[DESKPROG_PATH];
    const Rule *r = find_rule(s, given);
    const char *name;
    int category;

    /* most files drop out here, without asking the disk */
    if (s->unknown ? r != NULL : !r || r->known.category == KNOWN_IGNORE) return TRUE;
    if (deskprog_kind(given) != PROG_FILE || !deskprog_full_path(given, path)) return TRUE;
    name = r ? rule_name(r, path) : (const char *)FilePart((STRPTR)path);
    category = r ? r->known.category : MAIN_OTHER;
    if (has_text(s->entered, path)) return s->unknown || report(s, PROGSCAN_PRESENT, path, name, category);
    if (has_text(s->taken, name)) return s->unknown || report(s, PROGSCAN_COPY, path, name, category);
    if (!add_text(s, &s->entered, path) || !add_text(s, &s->taken, name)) {
        *error = ERROR_NO_FREE_STORE;
        return FALSE;
    }
    return report(s, s->unknown ? PROGSCAN_UNKNOWN : PROGSCAN_KNOWN, path, name, category);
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

int progscan_step(ProgScan *s, LONG *error)
{
    Text *t = take_text(&s->drawers), *icons = NULL, *subs = NULL, **end;
    int result = PROGSCAN_READ;
    APTR old;

    *error = 0;
    if (!t) return PROGSCAN_END;
    old = set_requesters((APTR)-1);
    strcpy(s->path, t->text);
    FreeVec(t);
    if ((*error = read_drawer(s->path, &icons, &subs))) result = PROGSCAN_SKIPPED;
    /* to the end of the list: level by level */
    for (end = &s->drawers; *end; end = &(*end)->next) ;
    *end = subs;
    while ((t = take_text(&icons))) {
        if (result != PROGSCAN_FAILED && !stopped() && !use_file(s, t->text, error)) result = PROGSCAN_FAILED;
        FreeVec(t);
    }
    set_requesters(old);
    return result;
}
