/**
 * @file draw.c
 * @brief Drawing the bar and the start menu in the simple style of GadTools.
 */
#include <exec/types.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <graphics/text.h>
#include <graphics/gfxmacros.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>

#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>

#include <string.h>

#include "draw.h"
#include "icons.h"
#include "locale.h"

#define PADDING 6               /**< space left and right of a label */
#define ICON_GAP 4              /**< space around an icon */

BOOL draw_init(Canvas *c, struct Screen *screen)
{
    struct TextFont *font;
    const char *start = S(MSG_START);

    memset(c, 0, sizeof *c);
    c->screen = screen;
    if (!(c->dri = GetScreenDrawInfo(screen))) return FALSE;
    font = c->dri->dri_Font;

    InitRastPort(&c->rp);
    SetFont(&c->rp, font);
    c->width = screen->Width;
    c->height = font->tf_YSize + 11;
    c->start_width = TextLength(&c->rp, start, strlen(start)) + 4 * PADDING;
    /* an icon fits into a button also when it moves with a pressed one */
    if (c->height < ICON_SIZE + 8) c->height = ICON_SIZE + 8;
    c->row_height = font->tf_YSize + 4;
    if (c->row_height < ICON_SIZE + 2) c->row_height = ICON_SIZE + 2;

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
 * @param c The canvas, for the pens.
 * @param rp Where to draw.
 * @param b The box.
 * @param sunken Whether the box looks pressed.
 * @param fill Pen of the area.
 */
static void draw_box(Canvas *c, struct RastPort *rp, const Box *b, BOOL sunken, UWORD fill)
{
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
 * @brief Draw an icon at the left of a box and make the box smaller.
 * @param rp Where to draw.
 * @param b The box, afterwards the rest for the label.
 * @param app The application.
 * @param back Pen of the area behind the icon.
 * @param offset Moves the icon right and down (pressed button).
 */
static void draw_icon(struct RastPort *rp, Box *b, int app, UWORD back, int offset)
{
    int used = ICON_GAP + ICON_SIZE;

    /* the bitmap of the bar has no clipping */
    if (b->w < used + 2) return;
    icons_draw(rp, b->x + ICON_GAP + offset, b->y + (b->h - ICON_SIZE) / 2 + offset, app, back);
    b->x += used - PADDING + ICON_GAP;
    b->w -= used - PADDING + ICON_GAP;
}

/**
 * @brief Draw a text into a box, cut with "..." if it is too long.
 * @param c The canvas, for the font.
 * @param rp Where to draw.
 * @param b The box.
 * @param text The text.
 * @param pen Its pen.
 * @param center Whether it is centred, else it starts at the left.
 * @param offset Moves the text right and down (pressed button).
 */
static void draw_label(Canvas *c, struct RastPort *rp, const Box *b, const char *text, UWORD pen,
                       BOOL center, int offset)
{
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

int draw_button_width(const Canvas *c, int chars, BOOL icons)
{
    return chars * c->dri->dri_Font->tf_XSize + (icons ? ICON_SIZE : 0);
}

int draw_clock_width(Canvas *c, const char *text)
{
    int width = 2 * PADDING, digit = 0, w;
    char d;

    for (d = '0'; d <= '9'; d++) {
        w = TextLength(&c->rp, &d, 1);
        if (w > digit) digit = w;
    }
    for (; *text; text++)
        width += *text >= '0' && *text <= '9' ? digit : TextLength(&c->rp, text, 1);
    return width;
}

void draw_bar(Canvas *c, struct Window *win, const Layout *l, const BarState *s)
{
    const UWORD *pens = c->dri->dri_Pens;
    BOOL down = s->menu || s->pressed == LAYOUT_START;
    int i;

    /* the bar with a bright line at its upper edge */
    SetAPen(&c->rp, pens[BACKGROUNDPEN]);
    RectFill(&c->rp, 0, 0, c->width - 1, c->height - 1);
    SetAPen(&c->rp, pens[SHINEPEN]);
    Move(&c->rp, 0, 0);
    Draw(&c->rp, c->width - 1, 0);

    draw_box(c, &c->rp, &l->start, down, pens[BACKGROUNDPEN]);
    draw_label(c, &c->rp, &l->start, S(MSG_START), pens[TEXTPEN], TRUE, down);

    for (i = 0; i < l->count; i++) {
        const WinEntry *e = &s->windows.entry[i];
        BOOL active = e->id == s->current && !e->hidden;
        UWORD back = pens[active ? FILLPEN : BACKGROUNDPEN];
        Box b = l->button[i];

        down = s->pressed == i;
        /* only hidden windows are recessed, the active one has another colour */
        draw_box(c, &c->rp, &b, down || e->hidden, back);
        if (s->icons && e->app >= 0) draw_icon(&c->rp, &b, e->app, back, down);
        draw_label(c, &c->rp, &b, e->title, pens[active ? FILLTEXTPEN : TEXTPEN],
                   FALSE, down);
    }
    if (l->clock.w > 0) {
        draw_box(c, &c->rp, &l->clock, TRUE, pens[BACKGROUNDPEN]);
        draw_label(c, &c->rp, &l->clock, s->clock, pens[TEXTPEN], TRUE, 0);
    }
    BltBitMapRastPort(c->bitmap, 0, 0, win->RPort, 0, 0, c->width, c->height, 0xC0);
}

int draw_popup_width(Canvas *c, const char *text, BOOL icon)
{
    /* the arrow is about as wide as half a row */
    return TextLength(&c->rp, text, strlen(text)) + 4 * PADDING + c->row_height / 2 +
           (icon ? ICON_SIZE + ICON_GAP : 0);
}

void draw_popup_frame(Canvas *c, struct Window *win)
{
    const UWORD *pens = c->dri->dri_Pens;
    Box b = { 0, 0, win->Width, win->Height };

    SetFont(win->RPort, c->dri->dri_Font);
    draw_box(c, win->RPort, &b, FALSE, pens[BACKGROUNDPEN]);
}

/**
 * @brief Draw an arrow.
 * @param rp Where to draw, the pen is set.
 * @param x Horizontal centre.
 * @param y Vertical centre.
 * @param size Distance from the centre to the edges.
 * @param flags ROW_SUBMENU, ROW_UP or ROW_DOWN gives the direction.
 */
static void draw_arrow(struct RastPort *rp, int x, int y, int size, int flags)
{
    int i;

    /* lines that become shorter towards the tip */
    for (i = 0; i <= size; i++) {
        if (flags & ROW_SUBMENU) {
            Move(rp, x - size / 2 + i, y - size + i);
            Draw(rp, x - size / 2 + i, y + size - i);
        } else {
            int line = flags & ROW_UP ? y + size / 2 - i : y - size / 2 + i;

            Move(rp, x - size + i, line);
            Draw(rp, x + size - i, line);
        }
    }
}

void draw_popup_row(Canvas *c, struct Window *win, int row, const char *text, int app,
                    int flags)
{
    const UWORD *pens = c->dri->dri_Pens;
    struct RastPort *rp = win->RPort;
    BOOL active = (flags & ROW_ACTIVE) && !(flags & ROW_DISABLED);
    UWORD pen = pens[active ? FILLTEXTPEN : TEXTPEN];
    int size = c->row_height / 4;
    Box b;

    b.x = POPUP_BORDER;
    b.y = POPUP_BORDER + row * c->row_height;
    b.w = win->Width - 2 * POPUP_BORDER;
    b.h = c->row_height;
    if (flags & ROW_SEPARATOR) {
        SetAPen(rp, pens[SHADOWPEN]);
        RectFill(rp, b.x, b.y, b.x + b.w - 1, b.y);
        SetAPen(rp, pens[SHINEPEN]);
        RectFill(rp, b.x, b.y + 1, b.x + b.w - 1, b.y + 1);
        b.y += 2;
        b.h -= 2;
    }
    SetAPen(rp, pens[active ? FILLPEN : BACKGROUNDPEN]);
    RectFill(rp, b.x, b.y, b.x + b.w - 1, b.y + b.h - 1);
    if (app != NO_ICON) draw_icon(rp, &b, app, pens[active ? FILLPEN : BACKGROUNDPEN], 0);
    if (flags & ROW_SUBMENU) {
        SetAPen(rp, pen);
        draw_arrow(rp, b.x + b.w - PADDING - size, b.y + b.h / 2, size, ROW_SUBMENU);
        b.w -= 2 * size + PADDING;
    } else if (flags & (ROW_UP | ROW_DOWN)) {
        SetAPen(rp, pen);
        draw_arrow(rp, b.x + b.w / 2, b.y + b.h / 2, size, flags);
    }
    draw_label(c, rp, &b, text, pen, FALSE, 0);
    if (flags & ROW_DISABLED) {
        /* every fourth dot in the background colour, like Intuition's menus */
        static const UWORD ghost[2] = { 0x8888, 0x2222 };

        SetAfPt(rp, (UWORD *)ghost, 1);
        SetDrMd(rp, JAM1);
        SetAPen(rp, pens[BACKGROUNDPEN]);
        RectFill(rp, POPUP_BORDER, b.y, win->Width - POPUP_BORDER - 1, b.y + b.h - 1);
        SetAfPt(rp, NULL, 0);
    }
}
