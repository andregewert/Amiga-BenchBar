/**
 * @file drops.c
 * @brief Icons of the Workbench that are dropped on the bar.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <graphics/rastport.h>
#include <intuition/intuition.h>
#include <utility/hooks.h>
#include <workbench/startup.h>
#include <workbench/workbench.h>

#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/wb.h>

#include <string.h>

#include "drops.h"

#define PATH_SIZE 512               /**< longest path with NUL */
#define ZONES     (QUICK_MAX + 1)   /**< most zones, the last one is for the windows */

struct Library *WorkbenchBase = NULL;           /**< V44 for drop zones, or NULL */

static struct MsgPort *port;                    /**< gets the AppMessages, or NULL */
static struct AppWindow *app_window;            /**< the bar, or NULL */
static struct AppWindowDropZone *zone[ZONES];   /**< the zones or NULL */
static struct SignalSemaphore lock;             /**< for the two pictures */
static struct BitMap *normal_picture;           /**< the bar, or NULL */
static struct BitMap *pressed_picture;          /**< its buttons of applications pressed, or NULL */
static Box place[ZONES];                        /**< where they are, width 0: none */

void drops_open(void)
{
    InitSemaphore(&lock);
    if ((WorkbenchBase = OpenLibrary((STRPTR)"workbench.library", 44))) port = CreateMsgPort();
}

void drops_pictures(struct BitMap *normal, struct BitMap *pressed)
{
    ObtainSemaphore(&lock);
    normal_picture = pressed ? normal : NULL;
    pressed_picture = pressed;
    ReleaseSemaphore(&lock);
}

void drops_exit(void)
{
    if (port) DeleteMsgPort(port);
    if (WorkbenchBase) CloseLibrary(WorkbenchBase);
    port = NULL;
    WorkbenchBase = NULL;
}

/**
 * @brief Hook of the zones: show the button under the icon pressed, or end that.
 *
 * Runs in the task of the Workbench while the display is locked: only simple
 * drawing is allowed, and no waiting for the bar, which may wait for the display.
 *
 * @param hook The hook.
 * @param reserved NULL.
 * @param m The zone and what has happened.
 * @return Always 0.
 */
static ULONG mark(register struct Hook *hook __asm("a0"), register APTR reserved __asm("a2"),
                  register struct AppWindowDropZoneMsg *m __asm("a1"))
{
    const struct IBox *b = &m->adzm_DropZoneBox;
    struct BitMap *from;
    struct RastPort rp;

    if (m->adzm_Action != ADZMACTION_Enter && m->adzm_Action != ADZMACTION_Leave) return 0;
    if (!AttemptSemaphore(&lock)) return 0;
    from = m->adzm_Action == ADZMACTION_Enter ? pressed_picture : normal_picture;
    if (from) {
        rp = *m->adzm_RastPort;     /* the bar may be about to draw with this one */
        BltBitMapRastPort(from, b->Left, b->Top, &rp, b->Left, b->Top, b->Width, b->Height, 0xC0);
        WaitBlit();
    }
    ReleaseSemaphore(&lock);
    return 0;
}

/** The hook. */
static struct Hook mark_hook = { { NULL, NULL }, (ULONG (*)())mark, NULL, NULL };

/**
 * @brief Move, add or remove a zone.
 * @param i Its number.
 * @param b Its new place, width 0: none.
 */
static void set_zone(int i, const Box *b)
{
    struct IBox box;

    if (!memcmp(&place[i], b, sizeof *b)) return;
    if (zone[i]) RemoveAppWindowDropZone(app_window, zone[i]);
    zone[i] = NULL;
    place[i] = *b;
    if (!b->w) return;
    box.Left = b->x;
    box.Top = b->y;
    box.Width = b->w;
    box.Height = b->h;
    zone[i] = AddAppWindowDropZone(app_window, i, 0, WBDZA_Box, (ULONG)&box,
                                   i < QUICK_MAX ? WBDZA_Hook : TAG_IGNORE, (ULONG)&mark_hook,
                                   TAG_DONE);
}

void drops_update(struct Window *win, const Layout *l, const Box *targets, int count)
{
    static const Box none;
    Box windows = none;
    /* buttons of applications may be the first ones of the window buttons */
    int i, k = targets == l->button ? count : 0;

    if (!port) return;
    if (!app_window && !(app_window = AddAppWindowA(0, 0, win, port, NULL))) return;
    /* this one first: without any zone the whole bar would take icons */
    if (k < l->count) {
        windows = l->button[k];
        windows.w = (l->area.w ? l->area.x : win->Width) - windows.x;
    }
    set_zone(QUICK_MAX, &windows);
    for (i = 0; i < QUICK_MAX; i++) set_zone(i, i < count ? &targets[i] : &none);
}

void drops_detach(BOOL last)
{
    struct Message *msg;
    int i;

    if (!app_window) return;
    drops_pictures(NULL, NULL);
    for (i = 0; last && i < ZONES; i++) {
        if (zone[i]) RemoveAppWindowDropZone(app_window, zone[i]);
    }
    RemoveAppWindow(app_window);
    app_window = NULL;
    memset(zone, 0, sizeof zone);
    memset(place, 0, sizeof place);
    while ((msg = GetMsg(port))) ReplyMsg(msg);
}

ULONG drops_signal(void)
{
    return port ? 1UL << port->mp_SigBit : 0;
}

/**
 * @brief Collect the paths of the icons in a message.
 * @param msg The message.
 * @return The icons or NULL if none of them is a file, drawer or volume.
 */
static IconDrop *collect(const struct AppMessage *msg)
{
    ULONG head = sizeof(IconDrop) + msg->am_NumArgs * sizeof(char *);
    IconDrop *d;
    char *path;
    LONG i;

    if (msg->am_NumArgs < 1 || !(d = AllocVec(head + msg->am_NumArgs * PATH_SIZE, MEMF_ANY))) return NULL;
    path = (char *)d + head;
    d->x = msg->am_MouseX;
    d->y = msg->am_MouseY;
    d->count = 0;
    for (i = 0; i < msg->am_NumArgs; i++) {
        const struct WBArg *arg = &msg->am_ArgList[i];

        /* a drawer or volume has only a lock, a file also a name */
        if (!arg->wa_Lock || !NameFromLock(arg->wa_Lock, (STRPTR)path, PATH_SIZE)) continue;
        if (arg->wa_Name && *arg->wa_Name && !AddPart((STRPTR)path, (STRPTR)arg->wa_Name, PATH_SIZE)) continue;
        d->file[d->count++] = path;
        path += PATH_SIZE;
    }
    if (d->count) return d;
    FreeVec(d);
    return NULL;
}

IconDrop *drops_get(void)
{
    struct AppMessage *msg;
    IconDrop *d = NULL;

    while (!d && port && (msg = (struct AppMessage *)GetMsg(port))) {
        if (msg->am_Type == AMTYPE_APPWINDOW || msg->am_Type == AMTYPE_APPWINDOWZONE) d = collect(msg);
        ReplyMsg((struct Message *)msg);
    }
    return d;
}
