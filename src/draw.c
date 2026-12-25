/**
 * @file draw.c
 * @brief Drawing the bar in the simple style of GadTools.
 */
#include <exec/types.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <graphics/text.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>

#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>

#include <string.h>

#include "draw.h"

#define PADDING 6               /**< space left and right of a label */
#define START_LABEL "Start"     /**< label of the start button */

BOOL draw_init(Canvas *c, struct Screen *screen)
{
    struct TextFont *font;

    memset(c, 0, sizeof *c);
    c->screen = screen;
    if (!(c->dri = GetScreenDrawInfo(screen))) return FALSE;
    font = c->dri->dri_Font;

    InitRastPort(&c->rp);
    SetFont(&c->rp, font);
    c->width = screen->Width;
    c->height = font->tf_YSize + 11;
    c->start_width = TextLength(&c->rp, START_LABEL, strlen(START_LABEL)) + 4 * PADDING;
    c->button_width = 20 * font->tf_XSize;

    c->bitmap = AllocBitMap(c->width, c->height, GetBitMapAttr(screen->RastPort.BitMap, BMA_DEPTH),
                            BMF_MINPLANES, screen->RastPort.BitMap);
    c->rp.BitMap = c->bitmap;
    return c->bitmap != NULL;
}

void draw_exit(Canvas *c)
{
    if (c->bitmap) {
        WaitBlit();
        FreeBitMap(c->bitmap);
    }
    if (c->dri) FreeScreenDrawInfo(c->screen, c->dri);
    c->bitmap = NULL;
    c->dri = NULL;
}

/**
 * @brief Fill a box and draw a bevelled frame of one pixel.
 * @param c The canvas.
 * @param b The box.
 * @param sunken Whether the box looks pressed.
 * @param fill Pen of the area.
 */
static void draw_box(Canvas *c, const Box *b, BOOL sunken, UWORD fill)
{
    struct RastPort *rp = &c->rp;
    const UWORD *pens = c->dri->dri_Pens;
    int x2 = b->x + b->w - 1, y2 = b->y + b->h - 1;

    SetAPen(rp, fill);
    RectFill(rp, b->x, b->y, x2, y2);
    SetAPen(rp, pens[sunken ? SHADOWPEN : SHINEPEN]);
    Move(rp, b->x, y2);
    Draw(rp, b->x, b->y);
    Draw(rp, x2, b->y);
    SetAPen(rp, pens[sunken ? SHINEPEN : SHADOWPEN]);
    Move(rp, x2, b->y + 1);
    Draw(rp, x2, y2);
    Draw(rp, b->x + 1, y2);
}

/**
 * @brief Draw a text into a box, cut with "..." if it is too long.
 * @param c The canvas.
 * @param b The box.
 * @param text The text.
 * @param pen Its pen.
 * @param center Whether it is centred, else it starts at the left.
 * @param offset Moves the text right and down (pressed button).
 */
static void draw_label(Canvas *c, const Box *b, const char *text, UWORD pen, BOOL center,
                       int offset)
{
    struct RastPort *rp = &c->rp;
    struct TextFont *font = c->dri->dri_Font;
    struct TextExtent te;
    int room = b->w - 2 * PADDING, len = strlen(text), dots = 0, width, x;

    if (room <= 0) return;
    width = TextLength(rp, text, len);
    if (width > room) {
        dots = TextLength(rp, "...", 3);
        if (dots > room) dots = 0;
        len = TextFit(rp, text, len, &te, NULL, 1, room - dots, font->tf_YSize);
        width = room;
    }
    x = b->x + PADDING + (center ? (room - width) / 2 : 0) + offset;
    SetAPen(rp, pen);
    SetDrMd(rp, JAM1);
    Move(rp, x, b->y + (b->h - font->tf_YSize) / 2 + font->tf_Baseline + offset);
    Text(rp, text, len);
    if (dots) Text(rp, "...", 3);
}

void draw_bar(Canvas *c, struct Window *win, const Layout *l, const BarState *s)
{
    const UWORD *pens = c->dri->dri_Pens;
    BOOL down = s->pressed == LAYOUT_START;
    int i;

    /* the bar with a bright line at its upper edge */
    SetAPen(&c->rp, pens[BACKGROUNDPEN]);
    RectFill(&c->rp, 0, 0, c->width - 1, c->height - 1);
    SetAPen(&c->rp, pens[SHINEPEN]);
    Move(&c->rp, 0, 0);
    Draw(&c->rp, c->width - 1, 0);

    draw_box(c, &l->start, down, pens[BACKGROUNDPEN]);
    draw_label(c, &l->start, START_LABEL, pens[TEXTPEN], TRUE, down);

    for (i = 0; i < l->count; i++) {
        const WinEntry *e = &s->windows.entry[i];
        BOOL active = e->id == s->current && !e->hidden;

        down = s->pressed == i;
        draw_box(c, &l->button[i], active || down, pens[active ? FILLPEN : BACKGROUNDPEN]);
        draw_label(c, &l->button[i], e->title, pens[active ? FILLTEXTPEN : TEXTPEN], FALSE, down);
    }
    BltBitMapRastPort(c->bitmap, 0, 0, win->RPort, 0, 0, c->width, c->height, 0xC0);
}
