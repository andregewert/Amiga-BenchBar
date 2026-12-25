/**
 * @file drops.c
 * @brief Icons that are dropped on the windows of the editor.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/ports.h>
#include <dos/dos.h>
#include <dos/doshunks.h>
#include <workbench/startup.h>
#include <workbench/workbench.h>

#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/wb.h>
#include <clib/alib_protos.h>

#include <string.h>

#include "drops.h"

struct Library *WorkbenchBase = NULL;   /**< workbench.library or NULL */

static struct MsgPort *port;    /**< gets the AppMessages, or NULL */
static struct List queue;       /**< the icons (Drop) that wait */

void drops_open(void)
{
    NewList(&queue);
    if ((WorkbenchBase = OpenLibrary((STRPTR)"workbench.library", 37))) port = CreateMsgPort();
}

/**
 * @brief Write SYS: instead of the name of the boot volume.
 *
 * So the entry still works when the volume gets another name.
 *
 * @param path The path, #DROP_PATH bytes.
 */
static void use_sys(char *path)
{
    char sys[DROP_PATH];
    BPTR lock = Lock((STRPTR)"SYS:", ACCESS_READ);
    size_t n;

    if (!lock) return;
    if (NameFromLock(lock, (STRPTR)sys, sizeof sys) && (n = strlen(sys)) >= 4 &&
        sys[n - 1] == ':' && !strncmp(path, sys, n)) {
        memmove(path + 4, path + n, strlen(path + n) + 1);
        memcpy(path, "SYS:", 4);
    }
    UnLock(lock);
}

/**
 * @brief Find out what a file is.
 * @param path Its path.
 * @return An enum DropKind.
 */
static int file_kind(const char *path)
{
    BPTR lock = Lock((STRPTR)path, ACCESS_READ), fh;
    struct FileInfoBlock *fib;
    ULONG magic = 0;
    int kind = DROP_OTHER;

    if (!lock) return kind;
    if ((fib = AllocDosObject(DOS_FIB, NULL))) {
        if (Examine(lock, fib) && fib->fib_DirEntryType < 0) kind = DROP_PROJECT;
        FreeDosObject(DOS_FIB, fib);
    }
    UnLock(lock);
    if (kind == DROP_PROJECT && (fh = Open((STRPTR)path, MODE_OLDFILE))) {
        if (Read(fh, &magic, sizeof magic) == sizeof magic && magic == HUNK_HEADER)
            kind = DROP_PROGRAM;
        Close(fh);
    }
    return kind;
}

/**
 * @brief Append an icon to the queue.
 * @param msg The message.
 * @param arg The icon: a drawer has only a lock, a file also a name.
 */
static void enqueue(const struct AppMessage *msg, const struct WBArg *arg)
{
    Drop *d;

    if (!arg->wa_Lock || !(d = AllocVec(sizeof *d, MEMF_ANY))) return;
    if (!NameFromLock(arg->wa_Lock, (STRPTR)d->path, DROP_PATH) ||
        (*arg->wa_Name && !AddPart((STRPTR)d->path, (STRPTR)arg->wa_Name, DROP_PATH))) {
        FreeVec(d);
        return;
    }
    d->window = msg->am_ID;
    d->y = msg->am_MouseY;
    use_sys(d->path);
    d->kind = file_kind(d->path);
    AddTail(&queue, (struct Node *)d);
}

/** @brief Put the icons of all waiting messages into the queue. */
static void receive(void)
{
    struct AppMessage *msg;
    LONG i;

    while (port && (msg = (struct AppMessage *)GetMsg(port))) {
        if (msg->am_Type == AMTYPE_APPWINDOW) {
            for (i = 0; i < msg->am_NumArgs; i++) enqueue(msg, &msg->am_ArgList[i]);
        }
        ReplyMsg((struct Message *)msg);
    }
}

void drops_close(void)
{
    struct Node *n;

    receive();
    while ((n = RemHead(&queue))) FreeVec(n);
    if (port) DeleteMsgPort(port);
    if (WorkbenchBase) CloseLibrary(WorkbenchBase);
    port = NULL;
    WorkbenchBase = NULL;
}

ULONG drops_signal(void)
{
    return port ? 1UL << port->mp_SigBit : 0;
}

struct AppWindow *drops_add(struct Window *win, ULONG id)
{
    return port ? AddAppWindowA(id, 0, win, port, NULL) : NULL;
}

void drops_remove(struct AppWindow *aw)
{
    if (aw) RemoveAppWindow(aw);
}

BOOL drops_next(ULONG id, Drop *drop)
{
    struct Node *n;

    receive();
    for (n = queue.lh_Head; n->ln_Succ; n = n->ln_Succ) {
        if (((Drop *)n)->window != id) continue;
        Remove(n);
        *drop = *(Drop *)n;
        FreeVec(n);
        return TRUE;
    }
    return FALSE;
}

BOOL drops_icon(Drop *drop)
{
    char *path = drop->path;
    size_t n = strlen(path);
    BPTR lock;

    if (n + 10 > DROP_PATH) return FALSE;
    /* the icon of a disk */
    strcpy(path + n, n && path[n - 1] == ':' ? "Disk.info" : ".info");
    if ((lock = Lock((STRPTR)path, ACCESS_READ))) {
        UnLock(lock);
        return TRUE;
    }
    path[n] = 0;
    return drop->kind == DROP_PROJECT;
}
