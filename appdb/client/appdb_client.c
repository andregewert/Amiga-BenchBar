/**
 * @file appdb_client.c
 * @brief Client side of AppDb: hides the messages (see appdb.h).
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/ports.h>
#include <dos/dos.h>
#include <dos/dostags.h>

#include <proto/dos.h>
#include <proto/exec.h>

#include <stddef.h>
#include <string.h>

#include "appdb.h"

/**
 * @brief Send a message to AppDb and wait for the answer.
 * @param m The message, with command and arguments.
 * @return Its result.
 */
static LONG request(struct AppDbMessage *m)
{
    struct MsgPort *reply = CreateMsgPort(), *server;

    if (!reply) return APPDB_NOMEM;
    m->msg.mn_Node.ln_Type = NT_MESSAGE;
    m->msg.mn_ReplyPort = reply;
    m->msg.mn_Length = sizeof *m;
    m->version = APPDB_VERSION;
    m->task = FindTask(NULL);
    m->result = APPDB_NOTRUNNING;
    Forbid();
    if ((server = FindPort((STRPTR)APPDB_PORT))) PutMsg(server, &m->msg);
    Permit();
    if (server) {
        WaitPort(reply);
        GetMsg(reply);
    }
    DeleteMsgPort(reply);
    return m->result;
}

const AppList *appdb_get(ULONG signals)
{
    struct AppDbMessage m;

    memset(&m, 0, sizeof m);
    m.command = APPDB_GET;
    m.signals = signals;
    return request(&m) == APPDB_OK ? m.list : NULL;
}

void appdb_unsubscribe(void)
{
    struct AppDbMessage m;

    memset(&m, 0, sizeof m);
    m.command = APPDB_UNSUBSCRIBE;
    request(&m);
}

void appdb_release(const AppList *list)
{
    struct AppListBlock *block;
    ULONG users;

    if (!list) return;
    block = APPLIST_BLOCK(list);
    Forbid();
    users = --block->users;
    Permit();
    if (!users) FreeVec(block);
}

/**
 * @brief Lower case letter of a character (ISO-8859-1).
 * @param c The character.
 * @return The letter, or the character itself.
 */
static int lower(int c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7) ? c + 0x20 : c;
}

const AppEntry *appdb_find(const AppList *list, const char *id)
{
    ULONG i;

    for (i = 0; i < list->count; i++) {
        const UBYTE *a = (const UBYTE *)list->entry[i]->id, *b = (const UBYTE *)id;

        while (*a && lower(*a) == lower(*b)) a++, b++;
        if (!*a && !*b) return list->entry[i];
    }
    return NULL;
}

LONG appdb_open(const char *id, const char *const *files, ULONG count)
{
    struct AppDbMessage m;

    memset(&m, 0, sizeof m);
    m.command = APPDB_OPEN;
    m.id = id;
    m.files = files;
    m.nfiles = count;
    return request(&m);
}

LONG appdb_launch(const char *id)
{
    struct AppDbMessage m;

    memset(&m, 0, sizeof m);
    m.command = APPDB_LAUNCH;
    m.id = id;
    return request(&m);
}

LONG appdb_quick(const char *id, ULONG place)
{
    struct AppDbMessage m;

    memset(&m, 0, sizeof m);
    m.command = APPDB_QUICK;
    m.id = id;
    m.place = place;
    return request(&m);
}

LONG appdb_rescan(void)
{
    struct AppDbMessage m;

    memset(&m, 0, sizeof m);
    m.command = APPDB_RESCAN;
    return request(&m);
}

LONG appdb_quit(void)
{
    struct AppDbMessage m;

    memset(&m, 0, sizeof m);
    m.command = APPDB_QUIT;
    return request(&m);
}

ULONG appdb_version(void)
{
    struct AppDbMessage m;

    memset(&m, 0, sizeof m);
    m.command = APPDB_PING;
    return request(&m) == APPDB_OK ? m.version : 0;
}

BOOL appdb_running(void)
{
    BOOL running;

    Forbid();
    running = FindPort((STRPTR)APPDB_PORT) != NULL;
    Permit();
    return running;
}

BOOL appdb_start(void)
{
    char command[260];
    BPTR lock, in;

    /* PROGDIR: means another drawer in the new Shell, so use the full path */
    command[0] = '"';
    if (!NameFromLock(GetProgramDir(), (STRPTR)command + 1, sizeof command - 2) ||
        !AddPart((STRPTR)command + 1, (STRPTR)"AppDb", sizeof command - 2) ||
        !(lock = Lock((STRPTR)command + 1, ACCESS_READ))) {
        strcpy(command + 1, "C:AppDb");
        if (!(lock = Lock((STRPTR)command + 1, ACCESS_READ))) return FALSE;
    }
    UnLock(lock);
    strcat(command, "\"");

    if (!(in = Open((STRPTR)"NIL:", MODE_OLDFILE))) return FALSE;
    if (SystemTags((STRPTR)command, SYS_Input, (ULONG)in, SYS_Output, 0, SYS_Asynch, TRUE,
                   TAG_DONE) == -1) {
        Close(in);
        return FALSE;
    }
    return TRUE;
}
