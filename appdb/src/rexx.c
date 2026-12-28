/**
 * @file rexx.c
 * @brief ARexx port of AppDb, for scripts.
 *
 * rexxsyslib.library is only opened when the first message arrives: until
 * then nobody needs it, and whoever sends one has loaded it already.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/ports.h>
#include <dos/dos.h>
#include <rexx/storage.h>

#include <proto/exec.h>
#include <proto/rexxsyslib.h>

#include <string.h>

#include "desktop.h"
#include "appdb_rexx.h"
#include "rexx.h"

#define MAX_COMMAND 256     /**< longest command */
#define MAX_STEM    64      /**< longest name of a stem */
#define MAX_RESULT  65535   /**< longest string of ARexx */

struct RxsLib *RexxSysBase = NULL;  /**< V45 for SetRexxVarFromMsg() */

static struct MsgPort *port;        /**< the port or NULL */
static struct RexxMsg *current;     /**< the command that is being carried out */

BOOL rexx_open(void)
{
    BOOL free;

    if (!(port = CreateMsgPort())) return FALSE;
    port->mp_Node.ln_Name = (char *)APPDB_REXX_PORT;
    Forbid();
    if ((free = !FindPort((STRPTR)APPDB_REXX_PORT))) AddPort(port);
    Permit();
    if (!free) {
        DeleteMsgPort(port);
        port = NULL;
    }
    return free;
}

/**
 * @brief Take the next message that comes from ARexx.
 *
 * Anything else is sent back.
 *
 * @return The message or NULL.
 */
static struct RexxMsg *next_message(void)
{
    struct Message *msg;

    while ((msg = GetMsg(port))) {
        if (!RexxSysBase)
            RexxSysBase = (struct RxsLib *)OpenLibrary((STRPTR)"rexxsyslib.library", 45);
        if (RexxSysBase && IsRexxMsg((struct RexxMsg *)msg)) return (struct RexxMsg *)msg;
        ReplyMsg(msg);
    }
    return NULL;
}

/**
 * @brief Send the current message back.
 * @param rc The value for RC.
 * @param result The value for RESULT or NULL.
 * @param len Its length.
 */
static void answer(LONG rc, const char *result, ULONG len)
{
    current->rm_Result1 = rc;
    current->rm_Result2 = 0;
    if (!rc && result && (current->rm_Action & RXFF_RESULT)) {
        /* ARexx frees the string */
        current->rm_Result2 = (LONG)CreateArgstring((STRPTR)result, len);
        if (!current->rm_Result2) current->rm_Result1 = RETURN_ERROR;
    }
    ReplyMsg(&current->rm_Node);
    current = NULL;
}

void rexx_reply(LONG rc)
{
    answer(rc, NULL, 0);
}

void rexx_close(void)
{
    if (!port) return;
    RemPort(port);
    while ((current = next_message())) answer(RETURN_ERROR, NULL, 0);
    DeleteMsgPort(port);
    port = NULL;
    if (RexxSysBase) CloseLibrary((struct Library *)RexxSysBase);
    RexxSysBase = NULL;
}

ULONG rexx_signal(void)
{
    return port ? 1UL << port->mp_SigBit : 0;
}

RexxCommand rexx_next(const char **arg)
{
    static const struct {
        const char *name;
        RexxCommand command;
    } commands[] = {
        { "LIST", REXX_LIST }, { "LAUNCH", REXX_LAUNCH },
        { "RESCAN", REXX_RESCAN }, { "VERSION", REXX_VERSION }, { "QUIT", REXX_QUIT }
    };
    static char text[MAX_COMMAND];
    char *word = text, *rest, *end;
    ULONG i;

    *arg = "";
    if (!port || !(current = next_message())) return REXX_NONE;
    if (!ARG0(current) || strlen((char *)ARG0(current)) >= sizeof text) return REXX_UNKNOWN;
    strcpy(text, (char *)ARG0(current));

    while (*word == ' ') word++;
    for (rest = word; *rest && *rest != ' '; rest++) ;
    if (*rest) *rest++ = 0;
    while (*rest == ' ') rest++;
    for (end = rest + strlen(rest); end > rest && end[-1] == ' '; end--) ;
    if (end - rest >= 2 && *rest == '"' && end[-1] == '"') {
        rest++;
        end--;
    }
    *end = 0;
    *arg = rest;
    for (i = 0; i < sizeof commands / sizeof *commands; i++) {
        if (!latin1_icmp(word, commands[i].name)) return commands[i].command;
    }
    return REXX_UNKNOWN;
}

/**
 * @brief Append a number.
 * @param s End of the string.
 * @param n The number.
 * @return The new end.
 */
static char *append_number(char *s, ULONG n)
{
    char digits[12];
    int i = 0;

    do digits[i++] = '0' + n % 10; while (n /= 10);
    while (i > 0) *s++ = digits[--i];
    *s = 0;
    return s;
}

void rexx_reply_number(ULONG n)
{
    char text[12];

    answer(RETURN_OK, text, append_number(text, n) - text);
}

/**
 * @brief Set the variables for LIST with a stem.
 * @param apps The applications.
 * @param stem Name of the stem, with or without the final dot.
 * @return FALSE if the name is wrong or a variable could not be set.
 */
static BOOL set_stem(const AppList *apps, const char *stem)
{
    static const char *const names[] = { "ID", "NAME", "COMMENT", "PROGRAM", "CATEGORIES", "CATEGORY" };
    char var[MAX_STEM + 32], number[12], *base = var, *end;
    ULONG i, f;

    if (strlen(stem) >= MAX_STEM) return FALSE;
    /* ARexx keeps the names of variables in upper case */
    for (; *stem; stem++) *base++ = *stem >= 'a' && *stem <= 'z' ? *stem - 32 : *stem;
    if (base[-1] != '.') *base++ = '.';

    strcpy(base, "COUNT");
    append_number(number, apps->count);
    if (SetRexxVarFromMsg((STRPTR)var, current, (STRPTR)number)) return FALSE;
    for (i = 0; i < apps->count; i++) {
        const AppEntry *e = apps->entry[i];
        const char *values[sizeof names / sizeof *names];

        values[0] = e->id;
        values[1] = e->name;
        values[2] = e->comment;
        values[3] = e->program;
        values[4] = e->categories;
        values[5] = e->category;
        end = append_number(base, i);
        *end++ = '.';
        for (f = 0; f < sizeof names / sizeof *names; f++) {
            strcpy(end, names[f]);
            if (SetRexxVarFromMsg((STRPTR)var, current, (STRPTR)(values[f] ? values[f] : "")))
                return FALSE;
        }
    }
    return TRUE;
}

void rexx_reply_list(const AppList *apps, const char *stem)
{
    ULONG size = 1, i;
    char *text, *end;

    if (*stem) {
        answer(set_stem(apps, stem) ? RETURN_OK : RETURN_ERROR, NULL, 0);
        return;
    }
    for (i = 0; i < apps->count; i++) size += strlen(apps->entry[i]->id) + 1;
    if (size > MAX_RESULT || !(text = AllocVec(size, MEMF_ANY))) {
        answer(RETURN_ERROR, NULL, 0);
        return;
    }
    for (i = 0, end = text; i < apps->count; i++) {
        if (i) *end++ = '\n';
        strcpy(end, apps->entry[i]->id);
        end += strlen(end);
    }
    answer(RETURN_OK, text, end - text);
    FreeVec(text);
}
