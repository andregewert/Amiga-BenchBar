/**
 * @file main.c
 * @brief AppDb: commodity that knows the installed applications.
 *
 * Reads the desktop files of a drawer (SYS:S/Applications) at the start and
 * whenever dos.library reports a change of it, and answers the messages of
 * other programs (see appdb.h) and of ARexx scripts (see rexx.h). Not every file system reports changes, and
 * some do not report changed contents of a file: "AppDb RESCAN" helps.
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/ports.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/notify.h>
#include <libraries/commodities.h>

#include <proto/commodities.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/intuition.h>

#include <stddef.h>
#include <string.h>

#include "appdb.h"
#include "deskprog.h"
#include "launch.h"
#include "desktop.h"
#include "locale.h"
#include "quick.h"
#include "rexx.h"
#include "scan.h"

#define APPNAME      "AppDb"                /**< name of the program */
#define VERSION_TEXT "0.1 (25.12.2026)"     /**< version for $VER */
#define MAX_CLIENTS  16                     /**< most subscriptions */
#define SETTLE_TICKS 25                     /**< wait after a change, more may follow (1/50 s) */

/** Stack of the program (the Workbench may give only 4 KB). */
unsigned long __stack = 16384;

struct IntuitionBase *IntuitionBase = NULL; /**< for requesters */
struct Library *WorkbenchBase = NULL;       /**< V44 for OpenWorkbenchObject(), or NULL */
struct Library *CxBase = NULL;              /**< commodities.library */

/** Version string for the Version command. */
static const char verstag[] __attribute__((used)) = "$VER: " APPNAME " " VERSION_TEXT;

/** A program that wants to know about changes. */
struct Subscription {
    struct Task *task;  /**< the program, NULL if the place is free */
    ULONG signals;      /**< signal mask for it */
};

static struct Subscription clients[MAX_CLIENTS];    /**< the subscriptions */
static struct MsgPort *server;      /**< messages of the clients */
static BOOL server_public;          /**< whether the port is in the system list */
static struct MsgPort *cx_port;     /**< messages of commodities.library */
static CxObj *broker;               /**< our broker */
static struct NotifyRequest notify; /**< watches the drawer */
static BOOL notifying;              /**< whether it is active */
static BYTE notify_bit = -1;        /**< signal for changes of the drawer */
static const char *drawer = DESKPROG_DRAWER; /**< the drawer that is read */
static const AppList *apps;         /**< the current list */
static const char *langs[10];       /**< the user's languages */
static int nlangs;                  /**< their number */
static BOOL changed;                /**< whether we have changed files ourselves */

/**
 * @brief Set or end the subscription of a task.
 * @param task The task.
 * @param signals Its signal mask, 0 to end it.
 * @return FALSE if there are too many.
 */
static BOOL subscribe(struct Task *task, ULONG signals)
{
    int i, place = -1;

    for (i = MAX_CLIENTS - 1; i >= 0; i--) {
        if (!clients[i].task && place < 0) place = i;
        if (clients[i].task == task) {
            place = i;
            break;
        }
    }
    if (place < 0) return !signals;
    clients[place].task = signals ? task : NULL;
    clients[place].signals = signals;
    return TRUE;
}

/** @brief Signal all subscribed programs. */
static void tell_clients(void)
{
    int i;

    for (i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].task) Signal(clients[i].task, clients[i].signals);
    }
}

/** @brief Read the drawer; the old list stays if memory is short. */
static void rescan(void)
{
    const AppList *list = scan_drawer(drawer, langs, nlangs, FALSE);

    if (!list) return;
    appdb_release(apps);
    apps = list;
    tell_clients();
}

/**
 * @brief Start an application of the current list.
 * @param id Its name, without case like all names of files.
 * @param files Paths of files for it.
 * @param nfiles Their number.
 * @return An APPDB_... result.
 */
static LONG launch(const char *id, const char *const *files, ULONG nfiles)
{
    const AppEntry *app = appdb_find(apps, id);

    if (!app) return APPDB_NOTFOUND;
    return launch_start(apps, app, files, nfiles) ? APPDB_OK : APPDB_NOMEM;
}

/**
 * @brief Answer the waiting messages of the clients.
 * @return FALSE if AppDb shall quit.
 */
static BOOL serve(void)
{
    struct AppDbMessage *m;
    BOOL go_on = TRUE;

    while ((m = (struct AppDbMessage *)GetMsg(server))) {
        /* the only clients without a version are from before the first release */
        UWORD command = m->version ? m->command : 0;

        m->result = APPDB_OK;
        m->version = APPDB_VERSION;
        switch (command) {
        case APPDB_GET:
            if (m->signals && !subscribe(m->task, m->signals)) {
                m->result = APPDB_NOMEM;
                break;
            }
            Forbid();
            APPLIST_BLOCK(apps)->users++;
            Permit();
            m->list = apps;
            break;
        case APPDB_UNSUBSCRIBE: subscribe(m->task, 0); break;
        case APPDB_LAUNCH: m->result = launch(m->id, NULL, 0); break;
        case APPDB_OPEN: m->result = launch(m->id, m->files, m->nfiles); break;
        case APPDB_QUIT: go_on = FALSE; break;
        case APPDB_RESCAN: case APPDB_PING: break;
        case APPDB_QUICK:
            m->result = quick_set(drawer, apps, m->id, m->place);
            changed = TRUE;     /* some files may be written even after a failure */
            break;
        default: m->result = APPDB_UNSUPPORTED;
        }
        ReplyMsg(&m->msg);
        /* after the reply, so that nobody has to wait for the disk */
        if (command == APPDB_RESCAN) rescan();
    }
    return go_on;
}

/**
 * @brief Carry out the waiting commands of ARexx scripts.
 * @return FALSE if AppDb shall quit.
 */
static BOOL serve_rexx(void)
{
    const char *arg;
    BOOL go_on = TRUE;
    LONG result;

    for (;;) {
        switch (rexx_next(&arg)) {
        case REXX_NONE:
            return go_on;
        case REXX_LIST:
            rexx_reply_list(apps, arg);
            break;
        case REXX_LAUNCH:
            result = launch(arg, NULL, 0);
            rexx_reply(result == APPDB_OK ? RETURN_OK :
                       result == APPDB_NOTFOUND ? RETURN_WARN : RETURN_ERROR);
            break;
        case REXX_RESCAN:
            rescan();
            rexx_reply(RETURN_OK);
            break;
        case REXX_VERSION:
            rexx_reply_number(APPDB_VERSION);
            break;
        case REXX_QUIT:
            go_on = FALSE;
            rexx_reply(RETURN_OK);
            break;
        default:
            rexx_reply(RETURN_ERROR);
        }
    }
}

/**
 * @brief Handle the waiting messages of Exchange.
 * @return FALSE if AppDb shall quit.
 */
static BOOL handle_commodity(void)
{
    CxMsg *msg;
    BOOL go_on = TRUE;

    while ((msg = (CxMsg *)GetMsg(cx_port))) {
        ULONG type = CxMsgType(msg);
        LONG id = CxMsgID(msg);

        ReplyMsg((struct Message *)msg);
        if (type != CXM_COMMAND) continue;
        if (id == CXCMD_KILL) go_on = FALSE;
        else if (id == CXCMD_ENABLE) ActivateCxObj(broker, TRUE);
        else if (id == CXCMD_DISABLE) ActivateCxObj(broker, FALSE);
    }
    return go_on;
}

/**
 * @brief Make the drawer if necessary and watch it.
 */
static void watch_drawer(void)
{
    BPTR lock = Lock((STRPTR)drawer, ACCESS_READ);

    if (!lock) lock = CreateDir((STRPTR)drawer);
    if (lock) UnLock(lock);
    if ((notify_bit = AllocSignal(-1)) == -1) return;
    notify.nr_Name = (STRPTR)drawer;
    notify.nr_Flags = NRF_SEND_SIGNAL;
    notify.nr_stuff.nr_Signal.nr_Task = FindTask(NULL);
    notify.nr_stuff.nr_Signal.nr_SignalNum = notify_bit;
    notifying = StartNotify(&notify) != 0;
}

/**
 * @brief Register as a commodity.
 *
 * Only one AppDb can run: a second start ends silently, since several
 * programs may try to start it at the same time.
 *
 * @return TRUE on success.
 */
static BOOL open_broker(void)
{
    struct NewBroker nb;
    LONG error;

    memset(&nb, 0, sizeof nb);
    nb.nb_Version = NB_VERSION;
    nb.nb_Name = (STRPTR)APPNAME;
    nb.nb_Title = (STRPTR)APPNAME " " VERSION_TEXT;
    nb.nb_Descr = (STRPTR)S(MSG_CX_DESCR);
    nb.nb_Unique = NBU_UNIQUE;
    nb.nb_Port = cx_port;
    if (!(broker = CxBroker(&nb, &error))) return FALSE;
    ActivateCxObj(broker, TRUE);
    return TRUE;
}

/**
 * @brief Open libraries, ports and the broker, read the drawer.
 * @return TRUE on success.
 */
static BOOL setup(void)
{
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 39);
    CxBase = OpenLibrary((STRPTR)"commodities.library", 37);
    WorkbenchBase = OpenLibrary((STRPTR)"workbench.library", 44);
    if (!IntuitionBase || !CxBase) return FALSE;
    if (!(cx_port = CreateMsgPort()) || !(server = CreateMsgPort())) return FALSE;
    if (!open_broker()) return FALSE;

    /* watch first, then read: no change is missed */
    watch_drawer();
    if (!(apps = scan_drawer(drawer, langs, nlangs, FALSE))) return FALSE;
    server->mp_Node.ln_Name = (char *)APPDB_PORT;
    AddPort(server);
    server_public = TRUE;
    rexx_open();
    return TRUE;
}

/** @brief Close everything setup() opened. */
static void cleanup(void)
{
    struct Message *msg;

    rexx_close();
    if (server) {
        Forbid();
        if (server_public) RemPort(server);
        /* together: a client that finds no port any more may end at once */
        tell_clients();
        Permit();
        while ((msg = GetMsg(server))) {
            ((struct AppDbMessage *)msg)->result = APPDB_NOTRUNNING;
            ReplyMsg(msg);
        }
        DeleteMsgPort(server);
    }
    if (notifying) EndNotify(&notify);
    if (notify_bit != -1) FreeSignal(notify_bit);
    launch_wait();
    appdb_release(apps);
    if (broker) DeleteCxObjAll(broker);
    if (cx_port) {
        while ((msg = GetMsg(cx_port))) ReplyMsg(msg);
        DeleteMsgPort(cx_port);
    }
    if (WorkbenchBase) CloseLibrary(WorkbenchBase);
    if (CxBase) CloseLibrary(CxBase);
    if (IntuitionBase) CloseLibrary((struct Library *)IntuitionBase);
}

/** @brief Wait for events until Ctrl-C, Exchange or a client ends AppDb. */
static void run(void)
{
    ULONG serversig = 1UL << server->mp_SigBit, cxsig = 1UL << cx_port->mp_SigBit;
    ULONG notifysig = notify_bit != -1 ? 1UL << notify_bit : 0;
    BOOL go_on = TRUE;

    while (go_on) {
        ULONG got = Wait(serversig | cxsig | notifysig | rexx_signal() | SIGBREAKF_CTRL_C);

        if (got & SIGBREAKF_CTRL_C) go_on = FALSE;
        if ((got & serversig) && !serve()) go_on = FALSE;
        if ((got & rexx_signal()) && !serve_rexx()) go_on = FALSE;
        if ((got & cxsig) && !handle_commodity()) go_on = FALSE;
        /* after own changes also without a notification, but only once */
        if (go_on && ((got & notifysig) || changed)) {
            changed = FALSE;
            Delay(SETTLE_TICKS);
            SetSignal(0, notifysig);
            rescan();
        }
    }
}

/**
 * @brief Program start, from the Shell or the Workbench.
 * @param argc Number of arguments, 0 when started from the Workbench.
 * @param argv Unused, the arguments are read with ReadArgs().
 * @return A DOS return code.
 */
int main(int argc, char **argv)
{
    /** The arguments, in the order of the template. */
    enum { A_DRAWER, A_RESCAN, A_CHECK, A_QUIT, A_COUNT };
    struct Process *self = (struct Process *)FindTask(NULL);
    struct RDArgs *rda = NULL;
    LONG args[A_COUNT] = { 0 };
    APTR old_window = self->pr_WindowPtr;
    int rc = RETURN_OK;

    if (argc > 0 && !(rda = ReadArgs((STRPTR)"DRAWER,RESCAN/S,CHECK/S,QUIT/S", args, NULL))) {
        PrintFault(IoErr(), (STRPTR)APPNAME);
        return RETURN_ERROR;
    }
    if (args[A_DRAWER]) drawer = (const char *)args[A_DRAWER];
    locale_open();
    nlangs = locale_languages(langs, 10);
    /* TryExec may name a volume that is not there: no requesters */
    self->pr_WindowPtr = (APTR)-1;

    if (args[A_CHECK]) {
        appdb_release(scan_drawer(drawer, langs, nlangs, TRUE));
    } else if (args[A_RESCAN] || args[A_QUIT]) {
        LONG result = args[A_QUIT] ? appdb_quit() : appdb_rescan();

        if (result != APPDB_OK) {
            Printf((STRPTR)"%s\n", (LONG)S(MSG_NOTRUNNING));
            rc = RETURN_WARN;
        }
    } else {
        if (setup()) run();
        cleanup();
    }

    self->pr_WindowPtr = old_window;
    locale_close();
    if (rda) FreeArgs(rda);
    return rc;
}
