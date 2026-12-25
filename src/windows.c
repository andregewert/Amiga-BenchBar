/**
 * @file windows.c
 * @brief Looking at and controlling the windows of other programs.
 */
#include <exec/types.h>
#include <exec/execbase.h>
#include <dos/dosextens.h>
#include <graphics/clip.h>
#include <graphics/layers.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <intuition/screens.h>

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
    *menus = w && (w->Flags & WFLG_MENUSTATE);

    for (w = screen->FirstWindow; w && n < max; w = w->NextWindow) {
        WinEntry *e = &snap[n];
        BOOL titled = w->Title && w->Title[0];

        if (w == bar || !w->WLayer || (w->Flags & WFLG_BACKDROP)) continue;
        if (!titled && !(w->Flags & WFLG_DRAGBAR)) continue;
        e->id = w;
        e->layer = w->WLayer;
        e->hidden = (w->WLayer->Flags & LAYERHIDDEN) != 0;
        e->ours = 0;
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

void windows_focus(struct Screen *screen, const void *id)
{
    struct Window *w;

    if (!id) return;
    Forbid();
    if ((w = find_window(screen, id)) && !(w->WLayer->Flags & LAYERHIDDEN)) ActivateWindow(w);
    Permit();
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

void windows_program(struct Screen *screen, const void *id, char *name, int size)
{
    const struct Window *w;
    const struct Task *task = NULL;
    const struct CommandLineInterface *cli;
    const char *full = NULL;
    char path[256];
    ULONG len;

    name[0] = 0;
    path[0] = 0;
    Forbid();
    /* PA_SIGNAL: for other ports mp_SigTask is no task */
    if ((w = find_window(screen, id)) && w->UserPort &&
        (w->UserPort->mp_Flags & PF_ACTION) == PA_SIGNAL)
        task = w->UserPort->mp_SigTask;
    if (task && task_exists(task)) {
        full = task->tc_Node.ln_Name;
        if (task->tc_Node.ln_Type == NT_PROCESS &&
            (cli = BADDR(((const struct Process *)task)->pr_CLI)) &&
            cli->cli_Module && cli->cli_CommandName) {
            const UBYTE *command = BADDR(cli->cli_CommandName);

            len = command[0];
            if (len) {
                memcpy(path, command + 1, len);
                path[len] = 0;
                full = NULL;
            }
        }
        if (full) {
            strncpy(path, full, sizeof path - 1);
            path[sizeof path - 1] = 0;
        }
    }
    Permit();
    strncpy(name, appmatch_file(path), size - 1);
    name[size - 1] = 0;
}
