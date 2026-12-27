/**
 * @file area.c
 * @brief Let the user choose a part of the picture with the mouse.
 *
 * The frame is drawn in two colours and removed by copying the picture back.
 * Inverting would be simpler, but is invisible on a medium grey.
 */
#include <exec/lists.h>
#include <exec/memory.h>
#include <exec/types.h>
#include <dos/dos.h>
#include <graphics/gfxmacros.h>
#include <graphics/rastport.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>

#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>

#include <string.h>

#include "area.h"
#include "locale.h"

#define KEY_ESC  0x45       /**< raw key code */
#define SMALLEST 3          /**< an area must have so many columns and lines, else it was only a click */
#define COPY     0xC0       /**< minterm of the blitter: copy */
#define DASHES   0xF0F0     /**< pattern of the frame */

/** Lines of the pointer, and its size. */
#define POINTER_SIZE 15

/** A cross; both planes of each line, with the four words that sprites need. */
static const UWORD cross[(POINTER_SIZE + 2) * 2] = {
    0, 0,
    0x0380, 0x0100, 0x0380, 0x0100, 0x0380, 0x0100, 0x0380, 0x0100, 0x0380, 0x0100, 0x0000, 0x0000,
    0xF83E, 0x0000, 0xF83E, 0xF83E, 0xF83E, 0x0000,
    0x0000, 0x0000, 0x0380, 0x0100, 0x0380, 0x0100, 0x0380, 0x0100, 0x0380, 0x0100, 0x0380, 0x0100,
    0, 0
};

static struct BitMap *image;    /**< the picture */
static struct Window *win;      /**< the window */
static struct DrawInfo *dri;    /**< pens and font of the screen */

/**
 * @brief Copy a part of the picture into the window.
 * @param x Left edge.
 * @param y Upper edge.
 * @param w Width.
 * @param h Height.
 */
static void restore(LONG x, LONG y, LONG w, LONG h)
{
    BltBitMapRastPort(image, x, y, win->RPort, x, y, w, h, COPY);
}

/**
 * @brief Remove the frame of an area.
 * @param b The area.
 */
static void erase(const ShotBox *b)
{
    restore(b->left, b->top, b->width, 1);
    restore(b->left, b->top + b->height - 1, b->width, 1);
    restore(b->left, b->top, 1, b->height);
    restore(b->left + b->width - 1, b->top, 1, b->height);
}

/**
 * @brief Draw the frame of an area, on its outermost pixels.
 * @param b The area.
 */
static void frame(const ShotBox *b)
{
    struct RastPort *rp = win->RPort;
    LONG right = b->left + b->width - 1, bottom = b->top + b->height - 1;

    SetABPenDrMd(rp, dri->dri_Pens[SHADOWPEN], dri->dri_Pens[SHINEPEN], JAM2);
    SetDrPt(rp, DASHES);
    Move(rp, b->left, b->top);
    Draw(rp, right, b->top);
    Draw(rp, right, bottom);
    Draw(rp, b->left, bottom);
    Draw(rp, b->left, b->top);
    SetDrPt(rp, 0xFFFF);
}

/**
 * @brief Show what to do, at the top of the screen.
 * @param[out] box Its place.
 */
static void show_help(ShotBox *box)
{
    struct RastPort *rp = win->RPort;
    const char *text = S(MSG_HELP);
    LONG length = strlen(text);
    struct TextExtent extent;

    SetFont(rp, dri->dri_Font);
    length = TextFit(rp, (STRPTR)text, length, &extent, NULL, 1, win->Width - 16, dri->dri_Font->tf_YSize);
    box->width = TextLength(rp, (STRPTR)text, length) + 16;
    if (box->width > win->Width) box->width = win->Width;
    box->height = dri->dri_Font->tf_YSize + 8;
    box->left = (win->Width - box->width) / 2;
    box->top = win->Height / 8;
    SetABPenDrMd(rp, dri->dri_Pens[SHADOWPEN], 0, JAM1);
    RectFill(rp, box->left, box->top, box->left + box->width - 1, box->top + box->height - 1);
    SetAPen(rp, dri->dri_Pens[SHINEPEN]);
    RectFill(rp, box->left + 1, box->top + 1, box->left + box->width - 2, box->top + box->height - 2);
    SetAPen(rp, dri->dri_Pens[SHADOWPEN]);
    Move(rp, box->left + 8, box->top + 4 + dri->dri_Font->tf_Baseline);
    Text(rp, (STRPTR)text, length);
}

/**
 * @brief Handle the mouse until an area is chosen.
 * @param[out] box The area.
 * @return enum AreaResult.
 */
static int choose(ShotBox *box)
{
    ShotBox help, next;
    BOOL helping = TRUE, held = FALSE, drawn = FALSE;
    LONG x0 = 0, y0 = 0;

    show_help(&help);
    for (;;) {
        struct IntuiMessage *msg;
        BOOL moved = FALSE, released = FALSE, cancelled = FALSE;
        /* after a mere click there may be messages left */
        ULONG got = IsListEmpty(&win->UserPort->mp_MsgList) ?
                    Wait(1UL << win->UserPort->mp_SigBit | SIGBREAKF_CTRL_C) : SetSignal(0, 0);

        if (got & SIGBREAKF_CTRL_C) {
            /* it is meant for the whole program */
            SetSignal(SIGBREAKF_CTRL_C, SIGBREAKF_CTRL_C);
            return AREA_CANCELLED;
        }
        /* first all messages, then draw once: otherwise a slow computer lags behind */
        while (!released && (msg = (struct IntuiMessage *)GetMsg(win->UserPort))) {
            ULONG class = msg->Class;
            UWORD code = msg->Code;
            LONG x = msg->MouseX, y = msg->MouseY;

            ReplyMsg((struct Message *)msg);
            if (class == IDCMP_RAWKEY && code == KEY_ESC) cancelled = TRUE;
            if (class == IDCMP_MOUSEBUTTONS && code == MENUDOWN) cancelled = TRUE;
            if (class == IDCMP_MOUSEBUTTONS && code == SELECTDOWN) {
                held = TRUE;
                x0 = x;
                y0 = y;
            }
            if (!held) continue;
            shot_box(x0, y0, x, y, win->Width, win->Height, &next);
            moved = TRUE;
            released = class == IDCMP_MOUSEBUTTONS && code == SELECTUP;
        }
        if (cancelled) return AREA_CANCELLED;
        if (!moved) continue;
        if (helping) restore(help.left, help.top, help.width, help.height);
        helping = FALSE;
        if (drawn) erase(box);
        drawn = FALSE;
        *box = next;
        if (!released) {
            frame(box);
            drawn = TRUE;
        } else if (box->width >= SMALLEST && box->height >= SMALLEST) {
            return AREA_CHOSEN;
        } else {
            held = FALSE;
        }
    }
}

int area_select(struct Screen *screen, struct BitMap *picture, ShotBox *box)
{
    UWORD *pointer = AllocVec(sizeof cross, MEMF_CHIP);
    int result = AREA_FAILED;

    image = picture;
    win = NULL;
    if ((dri = GetScreenDrawInfo(screen))) {
        win = OpenWindowTags(NULL,
            WA_PubScreen, (ULONG)screen,
            WA_Left, 0,
            WA_Top, 0,
            WA_Width, screen->Width,
            WA_Height, screen->Height,
            WA_Borderless, TRUE,
            WA_Activate, TRUE,
            WA_RMBTrap, TRUE,
            WA_ReportMouse, TRUE,
            /* the picture comes at once, the background would only flicker */
            WA_BackFill, (ULONG)LAYERS_NOBACKFILL,
            WA_SmartRefresh, TRUE,
            WA_NoCareRefresh, TRUE,
            WA_IDCMP, IDCMP_MOUSEBUTTONS | IDCMP_MOUSEMOVE | IDCMP_RAWKEY,
            TAG_DONE);
    }
    if (win) {
        restore(0, 0, win->Width, win->Height);
        if (pointer) {
            CopyMem((APTR)cross, pointer, sizeof cross);
            SetPointer(win, pointer, POINTER_SIZE, 16, -8, -7);
        }
        result = choose(box);
        ClearPointer(win);
        WaitBlit();
        CloseWindow(win);
    }
    if (dri) FreeScreenDrawInfo(screen, dri);
    FreeVec(pointer);
    return result;
}
