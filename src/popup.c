/**
 * @file popup.c
 * @brief What the windows of the start menu and the context menu share.
 */
#include <exec/types.h>
#include <intuition/intuition.h>

#include <proto/exec.h>
#include <proto/intuition.h>

#include "popup.h"

struct Window *popup_open(Canvas *c, int left, int top, int width, int rows, BOOL activate)
{
    struct Window *win = OpenWindowTags(NULL,
        WA_CustomScreen, (ULONG)c->screen,
        WA_Left, left,
        WA_Top, top,
        WA_Width, width,
        WA_Height, rows * c->row_height + 2 * POPUP_BORDER,
        WA_Borderless, TRUE,
        WA_SmartRefresh, TRUE,
        WA_NoCareRefresh, TRUE,
        WA_RMBTrap, TRUE,
        WA_ReportMouse, TRUE,
        WA_Activate, activate,
        WA_IDCMP, IDCMP_MOUSEBUTTONS | IDCMP_MOUSEMOVE | IDCMP_RAWKEY,
        TAG_DONE);

    if (win) draw_popup_frame(c, win);
    return win;
}

BOOL popup_message(struct Window *win, ULONG *class, UWORD *code, int *x, int *y)
{
    struct IntuiMessage *msg;

    if (!win || !(msg = (struct IntuiMessage *)GetMsg(win->UserPort))) return FALSE;
    *class = msg->Class;
    *code = msg->Code;
    *x = msg->MouseX + win->LeftEdge;
    *y = msg->MouseY + win->TopEdge;
    ReplyMsg((struct Message *)msg);
    return TRUE;
}
