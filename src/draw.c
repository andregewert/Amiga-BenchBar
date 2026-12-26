/**
 * @file draw.c
 * @brief Drawing the bar, the menus and the calendar in the simple style of GadTools.
 */
#include <exec/types.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <graphics/text.h>
#include <graphics/view.h>
#include <graphics/gfxmacros.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>

#include <proto/diskfont.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>

#include <string.h>

#include "draw.h"
#include "icons.h"
#include "locale.h"
#include "settings.h"

#define PADDING 6               /**< space left and right of a label */
#define ICON_GAP 4              /**< space around an icon */
struct Library *DiskfontBase = NULL;    /**< V36 for OpenDiskFont(), or NULL; opened by main.c */

/** Half the height of an arrow in a menu; does not count the space around the text. */
#define ARROW_SIZE(c) (((c)->row_height - 2) / 4)

#define ROW_LEFT 64             /**< draw_arrow(): to the left, for the calendar */

/**
 * @brief Get a pen for a colour.
 * @param c The canvas.
 * @param rgb Red, green and blue with 32 bits each.
 * @return The pen, to be released, or -1 if the screen has no colour that is
 *         close enough.
 */
static LONG color_pen(Canvas *c, const ULONG *rgb)
{
    struct ColorMap *cm = c->screen->ViewPort.ColorMap;
    struct TagItem tags[] = { { OBP_Precision, PRECISION_GUI }, { TAG_DONE, 0 } };
    ULONG got[3];
    LONG pen;
    int i;

    if ((pen = ObtainBestPenA(cm, rgb[0], rgb[1], rgb[2], tags)) < 0) return -1;
    GetRGB32(cm, pen, 1, got);
    for (i = 0; i < 3; i++) {
        int d = (int)(got[i] >> 24) - (int)(rgb[i] >> 24);

        if (d < -12 || d > 12) {
            ReleasePen(cm, pen);
            return -1;
        }
    }
    return pen;
}

/**
 * @brief Get a pen for a mixture of two colours of the screen.
 * @param c The canvas.
 * @param from Pen of the first colour.
 * @param to Pen of the second one.
 * @param percent Share of the second one.
 * @return The pen, to be released, or -1 if the screen has no colour that
 *         differs from the first one.
 */
static LONG mix_pen(Canvas *c, UWORD from, UWORD to, int percent)
{
    struct ColorMap *cm = c->screen->ViewPort.ColorMap;
    ULONG a[3], b[3], mix[3];
    int i;

    GetRGB32(cm, from, 1, a);
    GetRGB32(cm, to, 1, b);
    for (i = 0; i < 3; i++) {
        int x = a[i] >> 24, y = b[i] >> 24;

        mix[i] = (ULONG)(x + (y - x) * percent / 100) * 0x01010101UL;
    }
    /* the nearest colour may be one of the two themselves, or something else */
    return color_pen(c, mix);
}

/**
 * @brief Open the font.
 * @param c The canvas with screen and DrawInfo.
 * @param setting See draw_init().
 */
static void open_font(Canvas *c, const char *setting)
{
    char name[FONT_SIZE + 8];
    struct TextAttr attr;

    c->font = c->dri->dri_Font;
    attr.ta_YSize = settings_font(setting, name, sizeof name);
    if (!attr.ta_YSize || !DiskfontBase) return;
    attr.ta_Name = (STRPTR)name;
    attr.ta_Style = FS_NORMAL;
    attr.ta_Flags = 0;
    if ((c->font = OpenDiskFont(&attr))) c->own_font = TRUE;
    else c->font = c->dri->dri_Font;
}

/**
 * @brief Find out where the capitals are inside the lines of the font.
 *
 * A text looks centred if its capitals are: neither empty lines of the font
 * nor the few descenders count, see draw_label(). The bitmap is used for a trial.
 *
 * @param c The canvas with bitmap and font.
 */
static void measure_font(Canvas *c)
{
    static const char sample[] = "H";
    int width = TextLength(&c->rp, sample, 1), height = c->font->tf_YSize, x, y, last = -1;

    c->ink_top = 0;
    c->ink_height = height;
    if (width > c->width) return;
    SetAPen(&c->rp, 0);
    RectFill(&c->rp, 0, 0, width - 1, height - 1);
    SetAPen(&c->rp, 1);
    SetDrMd(&c->rp, JAM1);
    Move(&c->rp, 0, c->font->tf_Baseline);
    Text(&c->rp, sample, 1);
    for (y = 0; y < height; y++) {
        for (x = 0; x < width && !ReadPixel(&c->rp, x, y); x++) ;
        if (x == width) continue;
        if (last < 0) c->ink_top = y;
        last = y;
    }
    if (last >= 0) c->ink_height = last - c->ink_top + 1;
}

BOOL draw_init(Canvas *c, struct Screen *screen, const char *font)
{
    static const ULONG alert[3] = { 0xF5F5F5F5, 0xB4B4B4B4, 0x46464646 };   /* orange */
    const UWORD *pens;

    memset(c, 0, sizeof *c);
    c->light_pen = c->dim_pen = c->alert_pen = -1;
    c->screen = screen;
    if (!(c->dri = GetScreenDrawInfo(screen))) return FALSE;
    pens = c->dri->dri_Pens;
    open_font(c, font);

    InitRastPort(&c->rp);
    SetFont(&c->rp, c->font);
    c->width = screen->Width;
    c->height = c->font->tf_YSize + 13;
    /* an icon fits into a button also when it moves with a pressed one */
    if (c->height < ICON_SIZE + 10) c->height = ICON_SIZE + 10;
    c->row_height = c->font->tf_YSize + 6;
    if (c->row_height < ICON_SIZE + 4) c->row_height = ICON_SIZE + 4;

    c->bitmap = AllocBitMap(c->width, c->height, GetBitMapAttr(screen->RastPort.BitMap, BMA_DEPTH),
                            BMF_MINPLANES, screen->RastPort.BitMap);
    c->rp.BitMap = c->bitmap;
    if (!c->bitmap) return FALSE;
    measure_font(c);
    /* with the standard palette the tones of ReAction: 0xBDBDBD and 0x8A8A8A */
    c->light_pen = mix_pen(c, pens[BACKGROUNDPEN], pens[SHINEPEN], 23);
    c->dim_pen = mix_pen(c, pens[BACKGROUNDPEN], pens[SHADOWPEN], 19);
    c->alert_pen = color_pen(c, alert);
    return TRUE;
}

void draw_exit(Canvas *c)
{
    if (c->bitmap) {
        WaitBlit();
        FreeBitMap(c->bitmap);
    }
    if (c->light_pen >= 0) ReleasePen(c->screen->ViewPort.ColorMap, c->light_pen);
    if (c->dim_pen >= 0) ReleasePen(c->screen->ViewPort.ColorMap, c->dim_pen);
    if (c->alert_pen >= 0) ReleasePen(c->screen->ViewPort.ColorMap, c->alert_pen);
    if (c->own_font) CloseFont(c->font);
    if (c->dri) FreeScreenDrawInfo(c->screen, c->dri);
    c->bitmap = NULL;
    c->light_pen = c->dim_pen = c->alert_pen = -1;
    c->own_font = FALSE;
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
 * @param app The application or #ICON_MOTIF.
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
    struct TextFont *font = c->font;
    struct TextExtent te;
    int room = b->w - 2 * PADDING, len = strlen(text), dots = 0, width, x;
    int top = (b->h - c->ink_height) / 2 - c->ink_top, most = b->h - font->tf_YSize;

    /* centre the capitals, but keep all lines of the font inside: there is no clipping */
    if (top > most) top = most;
    if (top < 0) top = 0;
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
    Move(rp, x, b->y + top + font->tf_Baseline + offset);
    Text(rp, text, len);
    if (dots) Text(rp, "...", 3);
}

/**
 * @brief Width of a button that only has an icon.
 * @param c The canvas.
 * @return The width: about square, but with room for the icon.
 */
static int icon_button_width(const Canvas *c)
{
    int width = ICON_SIZE + 2 * ICON_GAP;

    return width < c->height ? c->height : width;
}

int draw_start_width(Canvas *c, int content)
{
    const char *start = S(MSG_START);
    int width = TextLength(&c->rp, start, strlen(start));

    if (content == CONTENT_ICONS) return icon_button_width(c);
    return content == CONTENT_BOTH ? 2 * ICON_GAP + ICON_SIZE + width + PADDING + 2 : width + 4 * PADDING;
}

int draw_button_width(const Canvas *c, int chars, int content)
{
    if (content == CONTENT_ICONS) return icon_button_width(c);
    return chars * c->font->tf_XSize + (content == CONTENT_BOTH ? ICON_SIZE : 0);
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

/**
 * @brief Draw the frame of a hidden window's button: flat, it is not there.
 * @param c The canvas.
 * @param b The button.
 */
static void draw_flat(Canvas *c, const Box *b)
{
    int x2 = b->x + b->w - 1, y2 = b->y + b->h - 1;

    if (c->dim_pen < 0) return;
    SetAPen(&c->rp, c->dim_pen);
    Move(&c->rp, b->x, b->y);
    Draw(&c->rp, x2, b->y);
    Draw(&c->rp, x2, y2);
    Draw(&c->rp, b->x, y2);
    Draw(&c->rp, b->x, b->y);
}

/**
 * @brief Make a button brighter on screens without a suitable colour.
 *
 * Every other dot gets the bright colour, as in Windows 95.
 *
 * @param c The canvas.
 * @param b The button.
 */
static void draw_dither(Canvas *c, const Box *b)
{
    static const UWORD dots[2] = { 0x5555, 0xAAAA };

    SetAfPt(&c->rp, (UWORD *)dots, 1);
    SetDrMd(&c->rp, JAM1);
    SetAPen(&c->rp, c->dri->dri_Pens[SHINEPEN]);
    RectFill(&c->rp, b->x + 1, b->y + 1, b->x + b->w - 2, b->y + b->h - 2);
    SetAfPt(&c->rp, NULL, 0);
}

/**
 * @brief Draw icon and text of a button.
 * @param c The canvas.
 * @param b The button.
 * @param content What it shows, enum ButtonContent.
 * @param app The application or #ICON_MOTIF.
 * @param text The text.
 * @param pen Pen of the text.
 * @param back Pen of the area behind the icon.
 * @param center Whether a text without an icon is centred.
 * @param down Whether the button is pressed.
 */
static void draw_content(Canvas *c, const Box *b, int content, int app, const char *text, UWORD pen,
                         UWORD back, BOOL center, BOOL down)
{
    Box rest = *b;

    if (content == CONTENT_ICONS) {
        /* the bitmap has no clipping */
        if (b->w > ICON_SIZE + 2)
            icons_draw(&c->rp, b->x + (b->w - ICON_SIZE) / 2 + down,
                       b->y + (b->h - ICON_SIZE) / 2 + down, app, back);
        return;
    }
    if (content == CONTENT_BOTH) draw_icon(&c->rp, &rest, app, back, down);
    draw_label(c, &c->rp, &rest, text, pen, center && content == CONTENT_TEXT, down);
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
    /* it ends before the edge of the screen */
    if (win->LeftEdge > 0) {
        Move(&c->rp, 0, 0);
        Draw(&c->rp, 0, c->height - 1);
    }
    if (win->LeftEdge + c->width < c->screen->Width) {
        SetAPen(&c->rp, pens[SHADOWPEN]);
        Move(&c->rp, c->width - 1, 1);
        Draw(&c->rp, c->width - 1, c->height - 1);
    }

    draw_box(c, &c->rp, &l->start, down, pens[BACKGROUNDPEN]);
    draw_content(c, &l->start, s->content, ICON_MOTIF(MOTIF_START), S(MSG_START), pens[TEXTPEN],
                 pens[BACKGROUNDPEN], TRUE, down);

    /* flat buttons, only a pressed one has a frame; a groove at the end */
    for (i = 0; i < l->quick_count; i++) {
        const Box *b = &l->quick[i];

        down = s->pressed == LAYOUT_QUICK - i;
        if (down) draw_box(c, &c->rp, b, TRUE, pens[BACKGROUNDPEN]);
        icons_draw(&c->rp, b->x + (b->w - ICON_SIZE) / 2 + down,
                   b->y + (b->h - ICON_SIZE) / 2 + down, s->quick[i], pens[BACKGROUNDPEN]);
    }
    if (i > 0) {
        const Box *b = &l->quick[i - 1];
        int x = b->x + b->w + 2;

        SetAPen(&c->rp, pens[SHADOWPEN]);
        RectFill(&c->rp, x, b->y + 1, x, b->y + b->h - 2);
        SetAPen(&c->rp, pens[SHINEPEN]);
        RectFill(&c->rp, x + 1, b->y + 1, x + 1, b->y + b->h - 2);
    }

    for (i = 0; i < l->count; i++) {
        const WinEntry *e = &s->windows.entry[i];
        BOOL active = e->id == s->current && !e->hidden;
        BOOL alert = e->urgent && s->flash && !active;
        UWORD back = pens[BACKGROUNDPEN], text = pens[TEXTPEN];
        Box b = l->button[i];

        down = s->pressed == i;
        if (active && c->light_pen >= 0) back = c->light_pen;
        if (alert && c->alert_pen >= 0) {
            back = c->alert_pen;
        } else if (alert) {
            back = pens[FILLPEN];
            text = pens[FILLTEXTPEN];
        }
        if (alert && e->hidden && !down) {
            SetAPen(&c->rp, back);
            RectFill(&c->rp, b.x, b.y, b.x + b.w - 1, b.y + b.h - 1);
        }
        if (e->hidden && !down) draw_flat(c, &b);
        else draw_box(c, &c->rp, &b, down || active, back);
        if (active && c->light_pen < 0) draw_dither(c, &b);
        draw_content(c, &b, s->content, e->app >= 0 ? e->app : ICON_MOTIF(MOTIF_WINDOW), e->title,
                     text, back, FALSE, down);
    }
    /* symbols and clock share an area */
    if (l->area.w > 0) draw_box(c, &c->rp, &l->area, TRUE, pens[BACKGROUNDPEN]);
    for (i = 0; i < l->tray_count; i++) {
        const Symbol *symbol = s->tray->symbol[i];
        const Box *b = &l->tray[i];
        int x = b->x + (b->w - ICON_SIZE) / 2, y = b->y + (b->h - ICON_SIZE) / 2;

        down = s->pressed == LAYOUT_TRAY - i;
        if (symbol->has_pixels)
            icons_draw_pixels(&c->rp, x + down, y + down, symbol->pixels, pens[BACKGROUNDPEN]);
        else
            icons_draw(&c->rp, x + down, y + down, ICON_MOTIF(MOTIF_WINDOW), pens[BACKGROUNDPEN]);
    }
    if (l->clock.w > 0) {
        draw_label(c, &c->rp, &l->clock, s->clock, pens[TEXTPEN], TRUE, 0);
    }
    BltBitMapRastPort(c->bitmap, 0, 0, win->RPort, 0, 0, c->width, c->height, 0xC0);
}

int draw_popup_width(Canvas *c, const char *text, BOOL icon)
{
    /* the arrow is about as wide as half a row */
    return TextLength(&c->rp, text, strlen(text)) + 4 * PADDING + 2 * ARROW_SIZE(c) +
           (icon ? ICON_SIZE + ICON_GAP : 0);
}

int draw_tip_width(Canvas *c, const char *text)
{
    return TextLength(&c->rp, text, strlen(text)) + 2 * (PADDING + POPUP_BORDER);
}

void draw_tip(Canvas *c, struct Window *win, const char *text)
{
    Box b;

    b.x = POPUP_BORDER;
    b.y = POPUP_BORDER;
    b.w = win->Width - 2 * POPUP_BORDER;
    b.h = win->Height - 2 * POPUP_BORDER;
    draw_label(c, win->RPort, &b, text, c->dri->dri_Pens[BARDETAILPEN], FALSE, 0);
}

void draw_popup_frame(Canvas *c, struct Window *win, BOOL plain)
{
    const UWORD *pens = c->dri->dri_Pens;
    struct RastPort *rp = win->RPort;
    Box b = { 0, 0, win->Width, win->Height };

    SetFont(rp, c->font);
    if (!plain) {
        draw_box(c, rp, &b, FALSE, pens[BACKGROUNDPEN]);
        return;
    }
    SetAPen(rp, pens[BARTRIMPEN]);
    RectFill(rp, 0, 0, b.w - 1, b.h - 1);
    SetAPen(rp, pens[BARBLOCKPEN]);
    RectFill(rp, 1, 1, b.w - 2, b.h - 2);
}

/**
 * @brief Draw an arrow.
 * @param rp Where to draw, the pen is set.
 * @param x Horizontal centre.
 * @param y Vertical centre.
 * @param size Distance from the centre to the edges.
 * @param flags ROW_SUBMENU (right), ROW_LEFT, ROW_UP or ROW_DOWN gives the direction.
 */
static void draw_arrow(struct RastPort *rp, int x, int y, int size, int flags)
{
    int i;

    /* lines that become shorter towards the tip */
    for (i = 0; i <= size; i++) {
        if (flags & ROW_SUBMENU) {
            Move(rp, x - size / 2 + i, y - size + i);
            Draw(rp, x - size / 2 + i, y + size - i);
        } else if (flags & ROW_LEFT) {
            Move(rp, x + size / 2 - i, y - size + i);
            Draw(rp, x + size / 2 - i, y + size - i);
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
    UWORD pen = pens[active ? FILLTEXTPEN : TEXTPEN], back = pens[active ? FILLPEN : BACKGROUNDPEN];
    int size = ARROW_SIZE(c);
    Box b;

    if (flags & ROW_PLAIN) {    /* the chosen one is inverted, as in Intuition's menus */
        pen = pens[active ? BARBLOCKPEN : BARDETAILPEN];
        back = pens[active ? BARDETAILPEN : BARBLOCKPEN];
    }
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
    SetAPen(rp, back);
    RectFill(rp, b.x, b.y, b.x + b.w - 1, b.y + b.h - 1);
    if (app != NO_ICON) draw_icon(rp, &b, app, back, 0);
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
        SetAPen(rp, back);
        RectFill(rp, POPUP_BORDER, b.y, win->Width - POPUP_BORDER - 1, b.y + b.h - 1);
        SetAfPt(rp, NULL, 0);
    }
}

int draw_calendar_width(Canvas *c, const char *const *weekdays, const char *const *months)
{
    int cell = TextLength(&c->rp, "88", 2), name = 0, i, w;

    for (i = 0; i < 7; i++) {
        w = TextLength(&c->rp, weekdays[i], strlen(weekdays[i]));
        if (w > cell) cell = w;
    }
    for (i = 0; i < 12; i++) {
        w = TextLength(&c->rp, months[i], strlen(months[i]));
        if (w > name) name = w;
    }
    cell += 2 * PADDING;
    /* the name has the five cells between the arrows */
    name += TextLength(&c->rp, " 8888", 5) + 2 * PADDING;
    if (5 * cell < name) cell = (name + 4) / 5;
    w = 7 * cell + 2 * POPUP_BORDER;
    return w > c->width ? c->width : w;
}

/**
 * @brief Place of a cell of the calendar.
 * @param c The canvas.
 * @param win The window of the calendar.
 * @param column Its column.
 * @param row Its row, the title is row 0.
 * @param[out] b The place.
 */
static void calendar_cell(const Canvas *c, const struct Window *win, int column, int row, Box *b)
{
    b->w = (win->Width - 2 * POPUP_BORDER) / 7;
    b->h = c->row_height;
    b->x = POPUP_BORDER + column * b->w;
    b->y = POPUP_BORDER + row * b->h;
}

CalendarPart draw_calendar_hit(const Canvas *c, const struct Window *win, int x, int y)
{
    Box b;

    calendar_cell(c, win, 0, 0, &b);
    if (y < b.y || y >= b.y + b.h || x < b.x || x >= b.x + 7 * b.w) return CAL_NONE;
    x = (x - b.x) / b.w;
    return x == 0 ? CAL_PREVIOUS : x == 6 ? CAL_NEXT : CAL_TITLE;
}

void draw_calendar_title(Canvas *c, struct Window *win, const CalendarView *v)
{
    const UWORD *pens = c->dri->dri_Pens;
    struct RastPort *rp = win->RPort;
    int i;

    for (i = 0; i < 3; i++) {
        static const struct {
            CalendarPart part;  /* the part */
            int column;         /* its first cell */
            int cells;          /* its width in cells */
        } parts[3] = { { CAL_PREVIOUS, 0, 1 }, { CAL_TITLE, 1, 5 }, { CAL_NEXT, 6, 1 } };
        BOOL active = v->hover == parts[i].part;
        UWORD pen = pens[active ? FILLTEXTPEN : TEXTPEN];
        Box b;

        calendar_cell(c, win, parts[i].column, 0, &b);
        b.w *= parts[i].cells;
        SetAPen(rp, pens[active ? FILLPEN : BACKGROUNDPEN]);
        RectFill(rp, b.x, b.y, b.x + b.w - 1, b.y + b.h - 1);
        if (parts[i].part == CAL_TITLE) {
            draw_label(c, rp, &b, v->title, pen, TRUE, 0);
        } else {
            SetAPen(rp, pen);
            draw_arrow(rp, b.x + b.w / 2, b.y + b.h / 2, ARROW_SIZE(c),
                       parts[i].part == CAL_NEXT ? ROW_SUBMENU : ROW_LEFT);
        }
    }
}

void draw_calendar(Canvas *c, struct Window *win, const CalendarView *v)
{
    const UWORD *pens = c->dri->dri_Pens;
    struct RastPort *rp = win->RPort;
    int i;
    Box b;

    draw_calendar_title(c, win, v);
    for (i = 0; i < 7 * (CAL_ROWS - 1); i++) {
        int day = i - 7 - v->first + 1;
        BOOL mark = i >= 7 && v->today && day == v->today;
        const char *text = "";
        char digits[3];

        calendar_cell(c, win, i % 7, 1 + i / 7, &b);
        SetAPen(rp, pens[mark ? FILLPEN : BACKGROUNDPEN]);
        RectFill(rp, b.x, b.y, b.x + b.w - 1, b.y + b.h - 1);
        if (i < 7) {
            text = v->weekday[i];
        } else if (day >= 1 && day <= v->days) {
            char *d = digits;

            if (day >= 10) *d++ = '0' + day / 10;
            *d++ = '0' + day % 10;
            *d = 0;
            text = digits;
        }
        draw_label(c, rp, &b, text, pens[mark ? FILLTEXTPEN : TEXTPEN], TRUE, 0);
    }
    /* a line below the weekdays */
    calendar_cell(c, win, 0, 1, &b);
    SetAPen(rp, pens[SHADOWPEN]);
    RectFill(rp, b.x, b.y + b.h - 2, b.x + 7 * b.w - 1, b.y + b.h - 2);
    SetAPen(rp, pens[SHINEPEN]);
    RectFill(rp, b.x, b.y + b.h - 1, b.x + 7 * b.w - 1, b.y + b.h - 1);
}
