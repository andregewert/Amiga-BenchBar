/**
 * @file commodity.c
 * @brief BenchBar as a commodity: Exchange, clicks with the right button, hotkeys.
 *
 * filter_input() runs in the task of input.device, which has a higher
 * priority than the program and does not wait inside the function. So plain
 * variables are enough for passing data in both directions.
 */
#include <exec/types.h>
#include <exec/ports.h>
#include <devices/inputevent.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <intuition/screens.h>
#include <libraries/commodities.h>

#include <proto/commodities.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <clib/alib_protos.h>

#include <string.h>

#include "commodity.h"

struct Library *CxBase = NULL;      /**< commodities.library or NULL */

static struct MsgPort *port;        /**< messages of Exchange */
static CxObj *broker;               /**< our broker */
static CxObj *hotkeys[3];           /**< filters from CXE_MENU on, NULL for no key */
static BYTE click_bit = -1;         /**< signal for a click */
static struct Task *task;           /**< the program */

/* shared with input.device */
static const struct Screen *volatile screen;    /**< screen of the bar, NULL: no bar */
static volatile WORD left;          /**< left edge of the bar */
static volatile WORD top;           /**< upper edge of the bar */
static volatile WORD width;         /**< its width */
static volatile WORD height;        /**< its height */
static volatile WORD click_x;       /**< position of the click in the bar */
static volatile WORD click_y;       /**< position of the click in the bar */
static volatile BOOL click_shift;   /**< whether Shift was held down then */
static volatile BOOL clicked;       /**< whether a click has to be reported */
static BOOL swallow_up;             /**< whether releasing the button is taken out, too */

/**
 * @brief Take clicks with the right button over the bar out of the input.
 *
 * Runs in the task of input.device, called with its arguments on the stack.
 *
 * @param msg The message with the input event.
 * @param obj The custom object.
 */
static void filter_input(CxMsg *msg, CxObj *obj)
{
    const struct InputEvent *ie;
    const struct Screen *s = screen;
    WORD x, y;

    if (CxMsgType(msg) != CXM_IEVENT || !(ie = CxMsgData(msg)) ||
        ie->ie_Class != IECLASS_RAWMOUSE)
        return;
    if (ie->ie_Code == (IECODE_RBUTTON | IECODE_UP_PREFIX)) {
        if (swallow_up) DisposeCxMsg(msg);
        swallow_up = FALSE;
        return;
    }
    if (ie->ie_Code != IECODE_RBUTTON || !s || IntuitionBase->FirstScreen != s) return;
    /* during a click with the left button Intuition may be moving a window */
    if (ie->ie_Qualifier & IEQUALIFIER_LEFTBUTTON) return;
    x = s->MouseX - left;
    y = s->MouseY - top;
    if (x < 0 || y < 0 || x >= width || y >= height) return;
    click_x = x;
    click_y = y;
    click_shift = (ie->ie_Qualifier & (IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT)) != 0;
    clicked = TRUE;
    swallow_up = TRUE;
    Signal(task, 1UL << click_bit);
    DisposeCxMsg(msg);
}

void commodity_open(const char *name, const char *title, const char *description)
{
    struct NewBroker nb;
    CxObj *custom;

    task = FindTask(NULL);
    if (!(CxBase = OpenLibrary((STRPTR)"commodities.library", 37))) return;
    if (!(port = CreateMsgPort()) || (click_bit = AllocSignal(-1)) == -1) return;
    memset(&nb, 0, sizeof nb);
    nb.nb_Version = NB_VERSION;
    nb.nb_Name = (STRPTR)name;
    nb.nb_Title = (STRPTR)title;
    nb.nb_Descr = (STRPTR)description;
    nb.nb_Unique = NBU_UNIQUE;
    nb.nb_Port = port;
    if (!(broker = CxBroker(&nb, NULL))) return;
    if ((custom = CxCustom(filter_input, 0))) AttachCxObj(broker, custom);
    ActivateCxObj(broker, TRUE);
}

void commodity_close(void)
{
    struct Message *msg;

    if (broker) DeleteCxObjAll(broker);
    broker = NULL;
    memset(hotkeys, 0, sizeof hotkeys);
    if (click_bit != -1) FreeSignal(click_bit);
    click_bit = -1;
    if (port) {
        while ((msg = GetMsg(port))) ReplyMsg(msg);
        DeleteMsgPort(port);
    }
    port = NULL;
    if (CxBase) CloseLibrary(CxBase);
    CxBase = NULL;
}

/**
 * @brief Set a key.
 * @param event What it reports.
 * @param key Its description, "" for none.
 */
static void set_key(CxEvent event, const char *key)
{
    CxObj **place = &hotkeys[event - CXE_MENU];

    if (*place) DeleteCxObjAll(*place);
    *place = NULL;
    if (!*key || !(*place = HotKey((STRPTR)key, port, event))) return;
    if (CxObjError(*place)) {
        DeleteCxObjAll(*place);
        *place = NULL;
        return;
    }
    AttachCxObj(broker, *place);
}

void commodity_hotkeys(const char *menu, const char *window)
{
    char back[80];
    IX ix;

    if (!broker) return;
    set_key(CXE_MENU, menu);
    set_key(CXE_NEXT, window);
    back[0] = 0;
    memset(&ix, 0, sizeof ix);
    ix.ix_Version = IX_VERSION;
    while (*window == ' ') window++;
    if (*window && strlen(window) < sizeof back - 6 && !ParseIX((STRPTR)window, &ix) &&
        !(ix.ix_Qualifier & (IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT))) {
        strcpy(back, "shift ");
        strcat(back, window);
    }
    set_key(CXE_PREVIOUS, back);
}

void commodity_watch(const struct Window *win)
{
    screen = NULL;
    if (!win) return;
    left = win->LeftEdge;
    top = win->TopEdge;
    width = win->Width;
    height = win->Height;
    screen = win->WScreen;
}

ULONG commodity_signals(void)
{
    return broker ? 1UL << port->mp_SigBit | 1UL << click_bit : 0;
}

CxEvent commodity_next(int *x, int *y)
{
    CxMsg *msg;

    if (!broker) return CXE_NONE;
    if (clicked) {
        clicked = FALSE;
        *x = click_x;
        *y = click_y;
        return click_shift ? CXE_SHIFT_RIGHT : CXE_RIGHT;
    }
    while ((msg = (CxMsg *)GetMsg(port))) {
        ULONG type = CxMsgType(msg);
        LONG id = CxMsgID(msg);
        const struct InputEvent *ie = type == CXM_IEVENT ? CxMsgData(msg) : NULL;
        /* a key held down would open and close the menu again and again */
        BOOL pressed = ie && !(ie->ie_Qualifier & IEQUALIFIER_REPEAT);

        ReplyMsg((struct Message *)msg);
        if (pressed && id >= CXE_MENU && id <= CXE_PREVIOUS) return id;
        if (type != CXM_COMMAND) continue;
        if (id == CXCMD_KILL) return CXE_QUIT;
        if (id == CXCMD_ENABLE) ActivateCxObj(broker, TRUE);
        else if (id == CXCMD_DISABLE) ActivateCxObj(broker, FALSE);
    }
    return CXE_NONE;
}
