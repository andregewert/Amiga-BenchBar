/**
 * @file rexx.c
 * @brief ARexx port of the bar, for scripts.
 *
 * rexxsyslib.library is only opened when the first message arrives: until
 * then nobody needs it, and whoever sends one has loaded it already.
 */
#include <exec/types.h>
#include <exec/ports.h>
#include <dos/dos.h>
#include <dos/rdargs.h>
#include <rexx/storage.h>

#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/rexxsyslib.h>
#include <proto/utility.h>

#include <string.h>

#include "benchbar.h"
#include "benchbar_rexx.h"
#include "rexx.h"
#include "server.h"
#include "system.h"

#define MAX_COMMAND 1024    /**< longest command, with its end */
#define MAX_ARGS    4       /**< most arguments of a command */

static struct MsgPort *port;    /**< the port or NULL */
static LONG (*report_program)(const char *program, BOOL on);    /**< see rexx_open() */

void rexx_open(LONG (*attention)(const char *program, BOOL on))
{
    BOOL free;

    report_program = attention;
    if (!(port = CreateMsgPort())) return;
    port->mp_Node.ln_Name = (char *)BAR_REXX_PORT;
    Forbid();
    if ((free = !FindPort((STRPTR)BAR_REXX_PORT))) AddPort(port);
    Permit();
    if (!free) {
        DeleteMsgPort(port);
        port = NULL;
    }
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
        if (system_rexx() && IsRexxMsg((struct RexxMsg *)msg)) return (struct RexxMsg *)msg;
        ReplyMsg(msg);
    }
    return NULL;
}

/**
 * @brief Send a message back.
 * @param msg The message.
 * @param rc The value for RC.
 */
static void answer(struct RexxMsg *msg, LONG rc)
{
    msg->rm_Result1 = rc;
    msg->rm_Result2 = 0;
    ReplyMsg(&msg->rm_Node);
}

void rexx_close(void)
{
    struct RexxMsg *msg;

    if (!port) return;
    RemPort(port);
    while ((msg = next_message())) answer(msg, RETURN_ERROR);
    DeleteMsgPort(port);
    port = NULL;
}

ULONG rexx_signal(void)
{
    return port ? 1UL << port->mp_SigBit : 0;
}

/**
 * @brief Take a word off the beginning of a command.
 * @param[in,out] text The command; afterwards what follows the word.
 * @param word The word expected.
 * @return FALSE if it begins with another one; nothing is taken then.
 */
static BOOL take_word(char **text, const char *word)
{
    char *p = *text;
    LONG length = strlen(word);

    while (*p == ' ') p++;
    if (Strnicmp((STRPTR)p, (STRPTR)word, length)) return FALSE;
    p += length;
    if (*p != ' ' && *p != '\n') return FALSE;
    *text = p;
    return TRUE;
}

/**
 * @brief Carry out a command.
 * @param text The command, ending with a line feed; is changed.
 * @param[out] changed Set to TRUE if the symbols have changed.
 * @return enum BarResult.
 */
static LONG carry_out(char *text, BOOL *changed)
{
    enum { SET, REMOVE, ATTENTION } command;
    static const char *const templates[] = {
        "NAME/A,IMAGE/K,HINT/K,COMMAND/K", "NAME/A", "PROGRAM/A,OFF/S"
    };
    LONG args[MAX_ARGS] = { 0, 0, 0, 0 }, result = BAR_BADARGS;
    struct RDArgs *source;

    if (take_word(&text, "SYMBOL")) {
        if (take_word(&text, "SET")) command = SET;
        else if (take_word(&text, "REMOVE")) command = REMOVE;
        else return BAR_UNKNOWN;
    } else if (take_word(&text, "ATTENTION")) {
        command = ATTENTION;
    } else {
        return BAR_UNKNOWN;
    }

    if (!(source = AllocDosObject(DOS_RDARGS, NULL))) return BAR_NOMEM;
    source->RDA_Source.CS_Buffer = (STRPTR)text;
    source->RDA_Source.CS_Length = strlen(text);
    source->RDA_Source.CS_CurChr = 0;
    source->RDA_Flags = RDAF_NOPROMPT;      /* a "?" must not wait for input */
    if (ReadArgs((STRPTR)templates[command], args, source)) {
        const char *name = (const char *)args[0];

        if (command == SET) {
            result = server_script_set(name, (const char *)args[1], (const char *)args[2],
                                       (const char *)args[3]);
        } else if (command == REMOVE) {
            result = server_script_remove(name);
        } else {
            result = report_program(name, !args[1]);
        }
        if (command != ATTENTION && result == BAR_OK) *changed = TRUE;
        FreeArgs(source);
    }
    FreeDosObject(DOS_RDARGS, source);
    return result;
}

BOOL rexx_events(void)
{
    static char text[MAX_COMMAND + 1];
    struct RexxMsg *msg;
    BOOL changed = FALSE;

    while (port && (msg = next_message())) {
        const char *command = (const char *)ARG0(msg);
        LONG result = BAR_BADARGS;

        if (command && strlen(command) < MAX_COMMAND) {
            strcpy(text, command);
            strcat(text, "\n");     /* ReadArgs() needs the end of the line */
            result = carry_out(text, &changed);
        }
        answer(msg, result == BAR_OK ? RETURN_OK :
                    result == BAR_NOTFOUND ? RETURN_WARN : RETURN_ERROR);
    }
    return changed;
}
