/**
 * @file windows.c
 * @brief Looking at and controlling the windows of other programs.
 */
#include <exec/types.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <devices/inputevent.h>
#include <dos/dos.h>
#include <dos/doshunks.h>
#include <dos/dosextens.h>
#include <graphics/clip.h>
#include <graphics/layers.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <intuition/screens.h>

#include <proto/commodities.h>
#include <proto/dos.h>
#include <proto/utility.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/layers.h>

#include <string.h>

#include "appmatch.h"
#include "windows.h"

int windows_snapshot(struct Screen *screen, struct Window *bar, WinEntry *snap, int max,
                     const void **active, int *menus)
{
    struct Window *w;
    ULONG lock;
    int n = 0;

    lock = LockIBase(0);
    w = IntuitionBase->ActiveWindow;
    *active = w;
    *menus = w && ((w->Flags & WFLG_MENUSTATE) ||
                   (w->WScreen == screen && !(w->Flags & (WFLG_BACKDROP | WFLG_DRAGBAR)) &&
                    w->Width >= screen->Width && w->Height >= screen->Height));

    for (w = screen->FirstWindow; w && n < max; w = w->NextWindow) {
        WinEntry *e = &snap[n];
        BOOL titled = w->Title && w->Title[0];

        if (w == bar || !w->WLayer || (w->Flags & WFLG_BACKDROP)) continue;
        if (!titled && !(w->Flags & WFLG_DRAGBAR)) continue;
        e->id = w;
        e->layer = w->WLayer;
        e->hidden = (w->WLayer->Flags & LAYERHIDDEN) != 0;
        e->ours = 0;
        e->together = 0;
        e->title[0] = 0;
        if (titled) {
            strncpy(e->title, (const char *)w->Title, WINLIST_TITLE - 1);
            e->title[WINLIST_TITLE - 1] = 0;
        }
        n++;
    }
    UnlockIBase(lock);
    return n;
}

int windows_covered(struct Screen *screen, const void *layer, const void *ignore)
{
    struct Layer_Info *li = &screen->LayerInfo;
    struct Layer *l, *f;
    int covered = 0;

    LockLayerInfo(li);
    for (l = li->top_layer; l && l != layer; l = l->back) ;
    if (l) {
        for (f = l->front; f && !covered; f = f->front) {
            covered = f != ignore && !(f->Flags & LAYERHIDDEN) &&
                      f->bounds.MinX <= l->bounds.MaxX && f->bounds.MaxX >= l->bounds.MinX &&
                      f->bounds.MinY <= l->bounds.MaxY && f->bounds.MaxY >= l->bounds.MinY;
        }
    }
    UnlockLayerInfo(li);
    return covered;
}

BOOL windows_under_mouse(struct Screen *screen, const struct Window *win)
{
    struct Layer *l;

    if (IntuitionBase->FirstScreen != screen) return FALSE;
    LockLayerInfo(&screen->LayerInfo);
    l = WhichLayer(&screen->LayerInfo, screen->MouseX, screen->MouseY);
    UnlockLayerInfo(&screen->LayerInfo);
    return l == win->WLayer;
}

int windows_depth(struct Screen *screen, const void *layer)
{
    struct Layer_Info *li = &screen->LayerInfo;
    struct Layer *l;
    int depth = 0;

    LockLayerInfo(li);
    for (l = li->top_layer; l && l != layer; l = l->back) ;
    while (l && (l = l->back)) depth++;
    UnlockLayerInfo(li);
    return depth;
}

/**
 * @brief Test whether a window is still open.
 *
 * To be called under Forbid(), so that the answer stays true. LockIBase()
 * may wait and interrupt the Forbid(), but it is in force again when the
 * window list is read.
 *
 * @param screen The screen.
 * @param id The window.
 * @return The window or NULL.
 */
static struct Window *find_window(struct Screen *screen, const void *id)
{
    struct Window *w;
    ULONG lock = LockIBase(0);

    for (w = screen->FirstWindow; w && w != id; w = w->NextWindow) ;
    UnlockIBase(lock);
    return w;
}

void windows_hide(struct Screen *screen, const void *id)
{
    struct Window *w;

    Forbid();
    if ((w = find_window(screen, id))) HideWindow(w);
    Permit();
}

void windows_show(struct Screen *screen, const void *id)
{
    struct Window *w;

    Forbid();
    if ((w = find_window(screen, id))) ShowWindow(w, WINDOW_FRONTMOST);
    Permit();
}

void windows_activate(struct Screen *screen, const void *id)
{
    struct Window *w;

    Forbid();
    if ((w = find_window(screen, id))) {
        WindowToFront(w);
        ActivateWindow(w);
    }
    Permit();
}

void windows_raise(struct Screen *screen, const void *id)
{
    struct Window *w;

    Forbid();
    if ((w = find_window(screen, id))) WindowToFront(w);
    Permit();
}

void windows_focus(struct Screen *screen, const void *id)
{
    struct Window *w;

    if (!id) return;
    Forbid();
    if ((w = find_window(screen, id)) && !(w->WLayer->Flags & LAYERHIDDEN)) ActivateWindow(w);
    Permit();
}

int windows_abilities(struct Screen *screen, const void *id)
{
    const struct Window *w;
    int can = 0;

    Forbid();
    if ((w = find_window(screen, id))) {
        if (w->Flags & WFLG_SIZEGADGET) can |= WINDOW_CAN_SIZE;
        if (w->Flags & WFLG_HASZOOM) can |= WINDOW_CAN_ZOOM;
        if ((w->Flags & WFLG_CLOSEGADGET) && !(w->Flags & WFLG_INREQUEST))
            can |= WINDOW_CAN_CLOSE;
    }
    Permit();
    return can;
}

void windows_back(struct Screen *screen, const void *id)
{
    struct Window *w;

    Forbid();
    if ((w = find_window(screen, id))) WindowToBack(w);
    Permit();
}

void windows_zoom(struct Screen *screen, const void *id)
{
    struct Window *w;

    Forbid();
    if ((w = find_window(screen, id))) ZipWindow(w);
    Permit();
}

/** A message of windows_close(). */
typedef struct CloseMessage {
    struct ExtIntuiMessage msg;     /**< the message; programs may expect the long form */
    struct CloseMessage *next;      /**< the next one that was sent */
} CloseMessage;

static CloseMessage *sent;          /**< messages that were not freed yet */

CloseResult windows_close(struct Screen *screen, const void *id)
{
    CloseMessage *m = AllocVec(sizeof *m, MEMF_PUBLIC | MEMF_CLEAR);
    CloseResult result = CLOSE_DONE;
    struct Window *w;

    if (!m) return CLOSE_DONE;
    Forbid();
    w = find_window(screen, id);
    if (w && (w->IDCMPFlags & IDCMP_CLOSEWINDOW) && w->UserPort) {
        struct IntuiMessage *im = &m->msg.eim_IntuiMessage;

        im->ExecMessage.mn_Length = sizeof m->msg - sizeof(struct Message);
        im->Class = IDCMP_CLOSEWINDOW;
        im->IAddress = w;
        im->IDCMPWindow = w;
        im->MouseX = w->MouseX;
        im->MouseY = w->MouseY;
        CurrentTime(&im->Seconds, &im->Micros);
        m->next = sent;
        sent = m;
        PutMsg(w->UserPort, (struct Message *)im);
        m = NULL;
    } else if (w && w != IntuitionBase->ActiveWindow) {
        result = CLOSE_ACTIVATE;
    } else if (w && CxBase) {
        struct InputEvent ie;

        memset(&ie, 0, sizeof ie);
        ie.ie_Class = IECLASS_CLOSEWINDOW;
        ie.ie_EventAddress = w;
        CurrentTime((ULONG *)&ie.ie_TimeStamp.tv_secs, (ULONG *)&ie.ie_TimeStamp.tv_micro);
        AddIEvents(&ie);
    }
    Permit();
    FreeVec(m);
    return result;
}

void windows_cleanup(void)
{
    CloseMessage **p = &sent, *m;

    while ((m = *p)) {
        if (m->msg.eim_IntuiMessage.ExecMessage.mn_Node.ln_Type == NT_FREEMSG) {
            *p = m->next;
            FreeVec(m);
        } else {
            p = &m->next;
        }
    }
}

/**
 * @brief Test whether a task exists. To be called under Forbid().
 *
 * A window can name a task that has already ended.
 *
 * @param task The task.
 * @return TRUE if it is ready or waiting, or is the caller.
 */
static BOOL task_exists(const struct Task *task)
{
    struct List *lists[2];
    struct Node *n;
    BOOL found = task == FindTask(NULL);
    int i;

    lists[0] = &SysBase->TaskReady;
    lists[1] = &SysBase->TaskWait;
    /* interrupts move tasks between the lists */
    Disable();
    for (i = 0; i < 2 && !found; i++) {
        for (n = lists[i]->lh_Head; n->ln_Succ && !found; n = n->ln_Succ)
            found = n == (const struct Node *)task;
    }
    Enable();
    return found;
}

/**
 * @brief The task that receives the messages of a window.
 *
 * To be called under Forbid(), so that the task stays.
 *
 * @param screen The screen.
 * @param id The window.
 * @return The task or NULL.
 */
static const struct Task *owner(struct Screen *screen, const void *id)
{
    const struct Window *w = find_window(screen, id);
    const struct Task *task;

    /* PA_SIGNAL: for other ports mp_SigTask is no task */
    if (!w || !w->UserPort || (w->UserPort->mp_Flags & PF_ACTION) != PA_SIGNAL) return NULL;
    task = w->UserPort->mp_SigTask;
    return task && task_exists(task) ? task : NULL;
}

/**
 * @brief Name of the program that a task runs; see windows_program().
 * @param task The task from owner(), still under Forbid().
 * @param[out] path Room for 256 characters; the name may have a path.
 */
static void task_program(const struct Task *task, char *path)
{
    const struct CommandLineInterface *cli;

    if (task->tc_Node.ln_Type == NT_PROCESS && (cli = BADDR(((const struct Process *)task)->pr_CLI)) &&
        cli->cli_Module && cli->cli_CommandName) {
        const UBYTE *command = BADDR(cli->cli_CommandName);
        ULONG len = command[0];

        memcpy(path, command + 1, len);
        path[len] = 0;
        if (len) return;
    }
    strncpy(path, task->tc_Node.ln_Name ? task->tc_Node.ln_Name : "", 255);
    path[255] = 0;
}

const void *windows_program(struct Screen *screen, const void *id, char *name, int size)
{
    const struct Task *task;
    char path[256];

    path[0] = 0;
    Forbid();
    if ((task = owner(screen, id))) task_program(task, path);
    Permit();
    strncpy(name, appmatch_file(path), size - 1);
    name[size - 1] = 0;
    return task;
}

/**
 * @brief Test if a path is an executable file.
 * @param path The path.
 * @return TRUE if it starts like the output of a linker.
 */
static BOOL is_program(const char *path)
{
    BPTR file = Open((STRPTR)path, MODE_OLDFILE);
    ULONG start = 0;

    if (!file) return FALSE;
    if (Read(file, &start, sizeof start) != sizeof start) start = 0;
    Close(file);
    return start == HUNK_HEADER;
}

/**
 * @brief Find the program of a process that has a name of its own.
 *
 * Some programs open their windows in a process they have started themselves,
 * Final Writer for example in "FW5_Process.0". The program is the one with the
 * name of the drawer, else the only one with an icon. If there are several, none
 * is taken.
 *
 * @param home Lock of the directory from program_dir().
 * @param[in,out] file In: a file in this directory that does not exist, out: the
 *        program, if one is found.
 * @param size Size of the buffer.
 * @return TRUE if one is found.
 */
static BOOL guess_program(BPTR home, char *file, int size)
{
    struct FileInfoBlock *fib = AllocDosObject(DOS_FIB, NULL);
    char path[256], drawer[108];
    int found = 0, len, i;

    if (!fib) return FALSE;
    *PathPart((STRPTR)file) = 0;
    if (Examine(home, fib) && strlen(file) < sizeof path) {
        strncpy(drawer, (const char *)fib->fib_FileName, sizeof drawer - 1);
        drawer[sizeof drawer - 1] = 0;
        strcpy(path, file);
        if (AddPart((STRPTR)path, (STRPTR)drawer, sizeof path) && is_program(path)) {
            found = 1;
        } else {
            /* a large drawer is not worth the time */
            for (i = 0; i < 300 && found < 2 && ExNext(home, fib); i++) {
                char other[256], name[108];

                /* a copy: ExNext() needs the block as it is */
                strncpy(name, (const char *)fib->fib_FileName, sizeof name - 1);
                name[sizeof name - 1] = 0;
                len = strlen(name) - 5;
                if (fib->fib_DirEntryType > 0 || len < 1 || Stricmp((STRPTR)name + len, (STRPTR)".info"))
                    continue;
                name[len] = 0;
                strcpy(other, file);
                if (!AddPart((STRPTR)other, (STRPTR)name, sizeof other) || !is_program(other)) continue;
                strcpy(path, other);
                found++;
            }
            if (i == 300) found = 0;
        }
    }
    FreeDosObject(DOS_FIB, fib);
    if (found != 1 || (int)strlen(path) >= size) return FALSE;
    strcpy(file, path);
    return TRUE;
}

/**
 * @brief The directory a task's program is expected in.
 *
 * That is the home directory. CreateNewProc() hands it on, but CreateProc()
 * does not (looked up in dos.library 47.30). A process started like that gets
 * its current directory from its program, if it has one: often the drawer of
 * the program. With a CLI it says nothing, since the user has chosen it.
 *
 * @param task The task from owner(), still under Forbid().
 * @return The lock, which belongs to the task, or 0.
 */
static BPTR program_dir(const struct Task *task)
{
    const struct Process *process = (const struct Process *)task;

    if (task->tc_Node.ln_Type != NT_PROCESS) return 0;
    if (process->pr_HomeDir || process->pr_CLI) return process->pr_HomeDir;
    return process->pr_CurrentDir;
}

BOOL windows_program_file(struct Screen *screen, const void *id, char *file, int size)
{
    struct StandardPacket *sp = AllocDosObject(DOS_STDPKT, NULL);
    struct MsgPort *port = CreateMsgPort();
    const struct Task *task;
    BPTR dir;
    BOOL sent = FALSE, ok = FALSE;
    char path[256];

    if (sp && port) {
        Forbid();
        if ((task = owner(screen, id)) && (dir = program_dir(task)) &&
            ((const struct FileLock *)BADDR(dir))->fl_Task) {
            task_program(task, path);
            sp->sp_Msg.mn_Node.ln_Name = (char *)&sp->sp_Pkt;
            sp->sp_Pkt.dp_Link = &sp->sp_Msg;
            sp->sp_Pkt.dp_Port = port;
            sp->sp_Pkt.dp_Type = ACTION_COPY_DIR;
            sp->sp_Pkt.dp_Arg1 = dir;
            PutMsg(((const struct FileLock *)BADDR(dir))->fl_Task, &sp->sp_Msg);
            sent = TRUE;
        }
        Permit();
    }
    if (sent) {
        struct Process *self = (struct Process *)FindTask(NULL);
        APTR old_window = self->pr_WindowPtr;
        BPTR lock;

        WaitPort(port);
        GetMsg(port);
        if ((lock = sp->sp_Pkt.dp_Res1)) {
            /* a missing volume must not bring up a requester */
            self->pr_WindowPtr = (APTR)-1;
            ok = *appmatch_file(path) && NameFromLock(lock, (STRPTR)file, size) &&
                 AddPart((STRPTR)file, (STRPTR)appmatch_file(path), size);
            if (ok && !is_program(file)) {
                BPTR there = Lock((STRPTR)file, SHARED_LOCK);

                /* a script, for example, is left as it is */
                if (there) UnLock(there);
                else ok = guess_program(lock, file, size);
            }
            UnLock(lock);
            self->pr_WindowPtr = old_window;
        }
    }
    if (port) DeleteMsgPort(port);
    if (sp) FreeDosObject(DOS_STDPKT, sp);
    return ok;
}
