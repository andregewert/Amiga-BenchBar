/**
 * @file launch.c
 * @brief Starts applications.
 *
 * A Shell started with SystemTags() copies the command path of the caller's
 * CLI, but the process here has none. It gets a copy of the path of the
 * Workbench process with NP_Path (as in Solitude's help.c).
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <intuition/intuition.h>
#include <workbench/workbench.h>

#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/wb.h>

#include <stddef.h>
#include <string.h>

#include "appdb.h"
#include "launch.h"
#include "locale.h"

/** Tells a new process what to start. */
struct LaunchMessage {
    struct Message msg;     /**< for exec */
    const AppList *list;    /**< keeps the application in memory */
    const AppEntry *app;    /**< the application */
};

/** A node of a CLI's path list (cli_CommandDir). */
struct PathNode {
    BPTR next;              /**< the next node (BPTR), 0 at the end */
    BPTR lock;              /**< a lock on the drawer */
};

static volatile LONG running;   /**< number of processes, changed under Forbid() */

/**
 * @brief Copy the command path of the Workbench process.
 * @return The copy (BPTR), 0 if there is none; the Shell frees it.
 */
static BPTR copy_path(void)
{
    struct Process *wb;
    struct CommandLineInterface *cli;
    BPTR first = 0, *link = &first, src = 0;

    /* DupLock() may break the Forbid(); the path list of the Workbench does
       not change while it runs, LoadWB sets it once */
    Forbid();
    wb = (struct Process *)FindTask((STRPTR)"Workbench");
    if (wb && wb->pr_Task.tc_Node.ln_Type == NT_PROCESS &&
        (cli = (struct CommandLineInterface *)BADDR(wb->pr_CLI)))
        src = cli->cli_CommandDir;
    while (src) {
        struct PathNode *from = (struct PathNode *)BADDR(src), *node;
        BPTR lock = DupLock(from->lock);

        if (!lock || !(node = AllocVec(sizeof *node, MEMF_PUBLIC))) {
            if (lock) UnLock(lock);
            break;
        }
        node->next = 0;
        node->lock = lock;
        *link = MKBADDR(node);
        link = &node->next;
        src = from->next;
    }
    Permit();
    return first;
}

/**
 * @brief Free a path list made by copy_path().
 * @param path Its first node (BPTR) or 0.
 */
static void free_path(BPTR path)
{
    while (path) {
        struct PathNode *node = (struct PathNode *)BADDR(path);

        path = node->next;
        UnLock(node->lock);
        FreeVec(node);
    }
}

/**
 * @brief Test whether a program has an icon.
 * @param program Its path.
 * @return TRUE if there is one.
 */
static BOOL has_icon(const char *program)
{
    char name[256];
    BPTR lock;

    if (strlen(program) + 6 > sizeof name) return FALSE;
    strcpy(name, program);
    strcat(name, ".info");
    if (!(lock = Lock((STRPTR)name, ACCESS_READ))) return FALSE;
    UnLock(lock);
    return TRUE;
}

/**
 * @brief Lock the drawer of a program.
 * @param program Its path.
 * @return The lock or 0.
 */
static BPTR lock_drawer(const char *program)
{
    char drawer[256];
    LONG len = (char *)PathPart((STRPTR)program) - program;

    if (!len || len >= (LONG)sizeof drawer) return 0;
    memcpy(drawer, program, len);
    drawer[len] = 0;
    return Lock((STRPTR)drawer, ACCESS_READ);
}

/**
 * @brief Run the command line of an application in a new Shell.
 * @param app The application.
 * @return TRUE on success.
 */
static BOOL run_command(const AppEntry *app)
{
    char window[160];
    const char *input = "NIL:";
    BPTR in, path;

    if (app->flags & APPF_TERMINAL) {
        char *p;

        strcpy(window, "CON:////");
        strncat(window, app->name, 80);
        for (p = window + 8; *p; p++) {
            if (*p == '/') *p = '-';
        }
        strcat(window, "/AUTO/CLOSE/WAIT");
        input = window;
    }
    if (!(in = Open((STRPTR)input, MODE_OLDFILE))) return FALSE;
    path = copy_path();
    /* asynchronous: the Shell closes the input and frees the path */
    if (SystemTags((STRPTR)app->command, SYS_Input, (ULONG)in, SYS_Output, 0, SYS_Asynch, TRUE,
                   SYS_UserShell, TRUE, path ? NP_Path : TAG_IGNORE, (ULONG)path,
                   TAG_DONE) == -1) {
        Close(in);
        free_path(path);
        return FALSE;
    }
    return TRUE;
}

/**
 * @brief Start an application.
 * @param app The application.
 * @return TRUE on success, else IoErr() tells the reason.
 */
static BOOL start(const AppEntry *app)
{
    BPTR lock, dir, old;
    BOOL ok, workbench;

    /* a Shell would report a missing program only to its NIL: output */
    if (strpbrk(app->program, ":/")) {
        if (!(lock = Lock((STRPTR)app->program, ACCESS_READ))) return FALSE;
        UnLock(lock);
    }
    workbench = (app->flags & APPF_WORKBENCH) ||
                (!(app->flags & (APPF_SHELL | APPF_ARGS | APPF_TERMINAL)) &&
                 WorkbenchBase && has_icon(app->program));

    dir = !workbench && app->path ? Lock((STRPTR)app->path, ACCESS_READ)
                                  : lock_drawer(app->program);
    old = dir ? CurrentDir(dir) : 0;
    if (workbench) {
        SetIoErr(0);
        ok = WorkbenchBase && OpenWorkbenchObject((STRPTR)app->program, TAG_DONE);
    } else {
        ok = run_command(app);
    }
    if (dir) {
        LONG err = IoErr();

        CurrentDir(old);
        UnLock(dir);
        SetIoErr(err);
    }
    return ok;
}

/** @brief Code of the new process. */
static void launcher(void)
{
    struct Process *self = (struct Process *)FindTask(NULL);
    struct LaunchMessage *m;

    WaitPort(&self->pr_MsgPort);
    m = (struct LaunchMessage *)GetMsg(&self->pr_MsgPort);
    if (!start(m->app)) {
        struct EasyStruct es = { sizeof es, 0, (STRPTR)"AppDb", NULL, NULL };
        char reason[82];
        LONG err = IoErr();
        ULONG args[3];

        reason[0] = 0;
        if (err) Fault(err, NULL, (STRPTR)reason, sizeof reason);
        es.es_TextFormat = (STRPTR)S(MSG_ERR_LAUNCH);
        es.es_GadgetFormat = (STRPTR)S(MSG_OK);
        args[0] = (ULONG)m->app->name;
        args[1] = (ULONG)m->app->program;
        args[2] = (ULONG)reason;
        EasyRequestArgs(NULL, &es, NULL, args);
    }
    appdb_release(m->list);
    FreeVec(m);
    /* stays in force until the process is gone: AppDb must not unload this code before */
    Forbid();
    running--;
}

BOOL launch_start(const AppList *list, const AppEntry *app)
{
    struct LaunchMessage *m = AllocVec(sizeof *m, MEMF_PUBLIC | MEMF_CLEAR);
    struct Process *p;

    if (!m) return FALSE;
    m->msg.mn_Length = sizeof *m;
    m->list = list;
    m->app = app;
    Forbid();
    p = CreateNewProcTags(NP_Entry, (ULONG)launcher, NP_Name, (ULONG)"AppDb launcher",
                          NP_StackSize, 16384, NP_WindowPtr, 0, TAG_DONE);
    if (p) {
        running++;
        APPLIST_BLOCK(list)->users++;
        PutMsg(&p->pr_MsgPort, &m->msg);
    }
    Permit();
    if (!p) FreeVec(m);
    return p != NULL;
}

void launch_wait(void)
{
    while (running) Delay(10);
}
