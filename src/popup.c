/**
 * @file popup.c
 * @brief What the windows of the menus and the calendar share.
 */
#include <exec/types.h>
#include <devices/inputevent.h>
#include <intuition/intuition.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/keymap.h>

#include <string.h>

#include "backdrop.h"
#include "popup.h"

#define NO_TEXT (IEQUALIFIER_CONTROL | IEQUALIFIER_LCOMMAND | IEQUALIFIER_RCOMMAND) /**< no typing */

struct Library *KeymapBase = NULL;  /**< V37 for MapRawKey(), or NULL; opened by main.c */

static int typed;                   /**< character of the last key, see popup_char() */
static BOOL shifted;                /**< see popup_shift() */

struct Window *popup_open(Canvas *c, int left, int top, int width, int height, BOOL activate,
                          int element, const struct Window *over)
{
    Pattern *ground = backdrop_create(c, left, top, width, height + 2 * c->border, element,
                                      over ? (const Pattern *)over->UserData : NULL);
    struct Window *win = OpenWindowTags(NULL,
        WA_CustomScreen, (ULONG)c->screen,
        WA_Left, left,
        WA_Top, top,
        WA_Width, width,
        WA_Height, height + 2 * c->border,
        WA_Borderless, TRUE,
        WA_SmartRefresh, TRUE,
        WA_NoCareRefresh, TRUE,
        WA_RMBTrap, TRUE,
        WA_ReportMouse, TRUE,
        WA_Activate, activate,
        WA_IDCMP, IDCMP_MOUSEBUTTONS | IDCMP_MOUSEMOVE | IDCMP_RAWKEY,
        TAG_DONE);

    if (!win) {
        backdrop_release(ground);
        return NULL;
    }
    win->UserData = (APTR)ground;
    draw_popup_frame(c, win, element);
    return win;
}

void popup_close(struct Window *win)
{
    Pattern *ground;

    if (!win) return;
    ground = (Pattern *)win->UserData;
    CloseWindow(win);
    backdrop_release(ground);
}

/**
 * @brief Find the character of a key with the user's keymap.
 * @param msg The message with the key.
 * @return See popup_char().
 */
static int map_key(const struct IntuiMessage *msg)
{
    struct InputEvent ie;
    UBYTE c[8];

    if (!KeymapBase || (msg->Code & IECODE_UP_PREFIX) || (msg->Qualifier & NO_TEXT)) return 0;
    memset(&ie, 0, sizeof ie);
    ie.ie_Class = IECLASS_RAWKEY;
    ie.ie_Code = msg->Code;
    ie.ie_Qualifier = msg->Qualifier;
    /* the keys before, for accents */
    if (msg->IAddress) ie.ie_EventAddress = *(APTR *)msg->IAddress;
    if (MapRawKey(&ie, (STRPTR)c, sizeof c, NULL) != 1) return 0;
    return c[0] >= ' ' && (c[0] < 0x7F || c[0] > 0xA0) ? c[0] : 0;
}

BOOL popup_message(struct Window *win, ULONG *class, UWORD *code, int *x, int *y)
{
    struct IntuiMessage *msg;

    if (!win || !(msg = (struct IntuiMessage *)GetMsg(win->UserPort))) return FALSE;
    *class = msg->Class;
    *code = msg->Code;
    *x = msg->MouseX + win->LeftEdge;
    *y = msg->MouseY + win->TopEdge;
    /* the reply makes the message invalid */
    typed = msg->Class == IDCMP_RAWKEY ? map_key(msg) : 0;
    shifted = (msg->Qualifier & (IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT)) != 0;
    ReplyMsg((struct Message *)msg);
    return TRUE;
}

int popup_char(void)
{
    return typed;
}

BOOL popup_shift(void)
{
    return shifted;
}
