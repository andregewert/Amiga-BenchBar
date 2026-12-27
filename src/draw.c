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

#include "badge.h"
#include "draw.h"
#include "icons.h"
#include "tint.h"
#include "locale.h"
#include "settings.h"

#define ICON_GAP 4              /**< space between an icon and the text */
#define MARKER_LIFT 2           /**< contents of a button are that much higher (twice), for the mark */
#define EXTRA_HEIGHT 4          /**< least room above and below the font: effects, pressed buttons */
struct Library *DiskfontBase = NULL;    /**< V36 for OpenDiskFont(), or NULL; opened by main.c */

#define ROW_LEFT 64             /**< draw_arrow(): to the left, for the calendar */

/**
 * @brief Obtain a pen for a colour.
 *
 * The system prefers a pen that another program has already obtained if its
 * colour is within the tolerance, and that of PRECISION_GUI is large enough to
 * be seen. Hicolor and truecolor screens have pens to spare, so they get
 * exactly the wanted colour. With a palette the icons need some, too.
 *
 * @param c The canvas.
 * @param r Red with 32 bits.
 * @param g Green with 32 bits.
 * @param b Blue with 32 bits.
 * @param precision The precision on screens with a palette (PRECISION_...).
 * @return The pen, to be released, or -1. If no pen is free, it is the one with
 *         the nearest colour.
 */
static LONG obtain_pen(Canvas *c, ULONG r, ULONG g, ULONG b, LONG precision)
{
    struct TagItem tags[] = { { OBP_Precision, 0 }, { TAG_DONE, 0 } };

    if (GetBitMapAttr(c->screen->RastPort.BitMap, BMA_DEPTH) > 8) precision = PRECISION_EXACT;
    tags[0].ti_Data = precision;
    return ObtainBestPenA(c->screen->ViewPort.ColorMap, r, g, b, tags);
}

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
    ULONG got[3];
    LONG pen;
    int i;

    if ((pen = obtain_pen(c, rgb[0], rgb[1], rgb[2], PRECISION_GUI)) < 0) return -1;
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
 * @brief Keep a pen until draw_exit().
 * @param c The canvas.
 * @param pen The pen, or -1.
 * @return The pen.
 */
static LONG hold(Canvas *c, LONG pen)
{
    if (pen >= 0) c->held[c->held_count++] = pen;
    return pen;
}

/**
 * @brief Get the pen for a colour of the theme.
 * @param c The canvas.
 * @param rgb The colour (0xRRGGBB) or #THEME_SCREEN.
 * @param standard The pen for #THEME_SCREEN.
 * @return The pen with the nearest colour.
 */
static LONG theme_pen(Canvas *c, long rgb, LONG standard)
{
    LONG pen;

    if (rgb == THEME_SCREEN) return standard;
    pen = hold(c, obtain_pen(c, (rgb >> 16 & 0xFF) * 0x01010101UL, (rgb >> 8 & 0xFF) * 0x01010101UL,
                             (rgb & 0xFF) * 0x01010101UL, PRECISION_IMAGE));
    return pen < 0 ? standard : pen;
}

/**
 * @brief The element that is visible through one without an area of its own.
 * @param e The element.
 * @return The bar, the menu, the context menu or the window switcher.
 */
static int behind(int e)
{
    switch (e) {
    case EL_CONTEXT_SELECTED: return EL_CONTEXT;
    case EL_SWITCHER_SELECTED: return EL_SWITCHER;
    case EL_SELECTED:
    case EL_SEARCH:
    case EL_SWITCHER: return EL_MENU;
    }
    return EL_BAR;
}

/**
 * @brief The pattern of an element.
 * @param c The canvas.
 * @param e The element.
 * @return The pattern, or NULL if the area has one colour.
 */
static const Pattern *pattern_of(const Canvas *c, int e)
{
    const Pattern *p;

    if (e == EL_SEARCH && c->search_pattern.bitmap) return &c->search_pattern;
    /* the chosen window in the switcher, that itself, the menu */
    while (c->theme.look[e].color[COL_BACK] == THEME_NONE) e = behind(e);
    if (c->tint[e].bitmap) return &c->tint[e];
    if (c->ground && c->ground->bitmap && (e == EL_MENU || e == EL_CONTEXT || e == EL_SWITCHER))
        return c->ground;
    p = e == EL_BAR ? &c->bar_pattern : e == EL_MENU ? &c->menu_pattern : NULL;
    return p && p->bitmap ? p : NULL;
}

/**
 * @brief Test whether an element has to be mixed with a picture behind it.
 *
 * If the screen has too few colours for that, the colour that the theme gives
 * for the area with the picture is used instead of it.
 *
 * @param c The canvas with theme.
 * @param e The element.
 * @return FALSE if its area has one colour.
 */
static BOOL over_picture(const Canvas *c, int e)
{
    const ThemeLook *look = &c->theme.look[e = behind(e)];

    return c->mixing && ((e == EL_BAR && c->theme.bar_pattern[0]) || look->opacity < 100 ||
                         ((e == EL_MENU || (e == EL_SWITCHER && look->color[COL_BACK] == THEME_NONE)) &&
                          c->theme.menu_pattern[0]));
}

/**
 * @brief Test whether an element has a translucent colour over the bar or a menu.
 * @param c The canvas with theme.
 * @param e The element.
 * @return TRUE if it has; FALSE for the menus themselves.
 */
static BOOL translucent(const Canvas *c, int e)
{
    const ThemeLook *look = &c->theme.look[e];

    return look->opacity < 100 && e != EL_MENU && e != EL_CONTEXT && e != EL_SWITCHER && look->color[COL_BACK] != THEME_NONE;
}

/**
 * @brief Mix the colour of an element with that of the area behind it.
 * @param c The canvas; the pens of what is behind the element are known.
 * @param e The element.
 */
static void mix_back(Canvas *c, int e)
{
    LONG *pen = c->pen[e];
    LONG mixed = hold(c, mix_pen(c, c->pen[behind(e)][COL_BACK], pen[COL_BACK], c->theme.look[e].opacity));

    if (mixed >= 0) pen[COL_BACK] = mixed;
}

/**
 * @brief The colour of the area of an element.
 * @param c The canvas with its pens.
 * @param e The element.
 * @return The colour (0xRRGGBB).
 */
static ULONG back_color(const Canvas *c, int e)
{
    ULONG rgb[3];

    GetRGB32(c->screen->ViewPort.ColorMap, c->pen[e][COL_BACK], 1, rgb);
    return rgb[0] >> 24 << 16 | rgb[1] >> 24 << 8 | rgb[2] >> 24;
}

/**
 * @brief Prepare the areas with a translucent colour over a pattern.
 *
 * The bar is drawn often, so this must not be done each time. The rows of
 * translucent menus are different, see fill_box().
 *
 * @param c The canvas with its pens and patterns.
 */
static void make_tints(Canvas *c)
{
    int e;

    if (!c->mixing) return;
    for (e = EL_START; e < EL_COUNT; e++) {
        const ThemeLook *look = &c->theme.look[e];
        const Pattern *p = behind(e) == EL_BAR ? &c->bar_pattern : &c->menu_pattern;

        if (!translucent(c, e) || !over_picture(c, e) || c->theme.look[behind(e)].opacity < 100) continue;
        if (!p->bitmap) {       /* the picture is missing */
            mix_back(c, e);
            continue;
        }
        tint_pattern(&c->tint[e], p, c->screen->Width, behind(e) == EL_BAR ? c->height : p->height,
                     c->screen, back_color(c, e), look->opacity);
    }
}

/**
 * @brief What icons_draw() has to know about the area of an element.
 * @param c The canvas.
 * @param e The element.
 * @return The pen or #ICONS_OVER.
 */
static int icon_back(const Canvas *c, int e)
{
    return pattern_of(c, e) ? ICONS_OVER : c->pen[e][COL_BACK];
}

/**
 * @brief Find the pens of all elements.
 * @param c The canvas with DrawInfo and theme.
 */
static void find_pens(Canvas *c)
{
    static const ULONG alert[3] = { 0xF5F5F5F5, 0xB4B4B4B4, 0x46464646 };   /* orange */
    const UWORD *pens = c->dri->dri_Pens;
    /* with the standard palette the tones of ReAction: 0xBDBDBD and 0x8A8A8A */
    LONG bright = hold(c, mix_pen(c, pens[BACKGROUNDPEN], pens[SHINEPEN], 23));
    LONG dim = hold(c, mix_pen(c, pens[BACKGROUNDPEN], pens[SHADOWPEN], 19));
    BOOL glass;
    LONG warning = hold(c, color_pen(c, alert));
    int e, i;

    for (e = 0; e < EL_COUNT; e++) {
        const ThemeLook *look = &c->theme.look[e];
        LONG *pen = c->pen[e], back, text;

        pen[COL_BACK] = pens[BACKGROUNDPEN];
        pen[COL_LIGHT] = pens[SHINEPEN];
        pen[COL_DARK] = pens[SHADOWPEN];
        pen[COL_TEXT] = pens[TEXTPEN];
        switch (e) {
        case EL_ACTIVE:
            if (bright >= 0) pen[COL_BACK] = bright;
            break;
        case EL_HIDDEN:
            pen[COL_DARK] = dim;
            break;
        case EL_ALERT:
            pen[COL_BACK] = warning >= 0 ? warning : pens[FILLPEN];
            if (warning < 0) pen[COL_TEXT] = pens[FILLTEXTPEN];
            break;
        case EL_SELECTED:
        case EL_SWITCHER_SELECTED:
            pen[COL_BACK] = pens[FILLPEN];
            pen[COL_TEXT] = pens[FILLTEXTPEN];
            break;
        /* these pens belong together: the text is readable with any palette */
        case EL_CONTEXT:
        case EL_HINT:
            pen[COL_BACK] = pens[BARBLOCKPEN];
            pen[COL_DARK] = pens[BARTRIMPEN];
            pen[COL_TEXT] = pens[BARDETAILPEN];
            break;
        case EL_SEARCH:
            if (look->color[COL_BACK] != THEME_SCREEN) break;
            pen[COL_BACK] = pens[BARBLOCKPEN];
            pen[COL_TEXT] = pens[BARDETAILPEN];
            break;
        case EL_CONTEXT_SELECTED:
            pen[COL_BACK] = pens[BARDETAILPEN];
            pen[COL_TEXT] = pens[BARBLOCKPEN];
            break;
        }
        back = pen[COL_BACK];
        text = pen[COL_TEXT];
        pen[COL_EFFECT] = pens[SHADOWPEN];
        pen[COL_CURSOR] = text;
        for (i = 0; i < COL_COUNT; i++) {
            if (look->color[i] == THEME_NONE) pen[i] = c->pen[behind(e)][COL_BACK];
            else pen[i] = theme_pen(c, look->color[i], pen[i]);
        }
        /* over one colour the result is one, too, and needs no picture */
        glass = translucent(c, e) && over_picture(c, e);
        if (translucent(c, e) && !glass) mix_back(c, e);
        /* the colour of a translucent area may be that of its text */
        if (pen[COL_BACK] == pen[COL_TEXT] && !glass) {   /* too few colours */
            pen[COL_BACK] = back;
            pen[COL_TEXT] = text;
        }
        if (look->color[COL_CURSOR] == THEME_SCREEN || pen[COL_CURSOR] == pen[COL_BACK])
            pen[COL_CURSOR] = pen[COL_TEXT];
        /* a dark shadow would hide a dark text */
        if (pen[COL_EFFECT] == pen[COL_TEXT]) pen[COL_EFFECT] = pen[COL_LIGHT];
        pen[PEN_LIGHT2] = pen[PEN_DARK2] = pen[PEN_FAINT] = -1;
        if ((e == EL_MENU && (c->theme.menu_pattern[0] || look->opacity < 100)) ||
            (e == EL_CONTEXT && look->opacity < 100)) {
            LONG faint = hold(c, mix_pen(c, pen[COL_TEXT], pen[COL_BACK], 50));

            if (faint != pen[COL_BACK]) pen[PEN_FAINT] = faint;
        }
        if (look->frame == FRAME_DOUBLE) {
            pen[PEN_LIGHT2] = hold(c, mix_pen(c, pen[COL_BACK], pen[COL_LIGHT], 50));
            pen[PEN_DARK2] = hold(c, mix_pen(c, pen[COL_BACK], pen[COL_DARK], 45));
        }
    }
    c->dither = bright < 0 && c->theme.look[EL_ACTIVE].color[COL_BACK] == THEME_SCREEN;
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

BOOL draw_init(Canvas *c, struct Screen *screen, const char *font, const Theme *theme)
{
    int icon = theme->bar_icon, least, size;

    memset(c, 0, sizeof *c);
    c->screen = screen;
    c->theme = *theme;
    if (!(c->dri = GetScreenDrawInfo(screen))) return FALSE;
    open_font(c, font);
    size = c->font->tf_YSize;

    InitRastPort(&c->rp);
    SetFont(&c->rp, c->font);
    c->width = screen->Width;
    least = size + EXTRA_HEIGHT;
    /* an icon needs less space than a text; it fits also when it moves with a pressed button */
    c->button_height = size + 2 * theme->bar_pad_y;
    if (c->button_height < icon + 2 * theme->bar_pad_y - 3)
        c->button_height = icon + 2 * theme->bar_pad_y - 3;
    if (c->button_height < least) c->button_height = least;
    if (c->button_height < icon + 2) c->button_height = icon + 2;
    if (c->button_height < theme->symbol_size + 2) c->button_height = theme->symbol_size + 2;
    c->height = c->button_height + 2 * theme->bar_margin + 1;
    c->row_height = size + 2 * theme->menu_pad_y;
    if (c->row_height < ICON_SIZE + 2 * theme->menu_pad_y - 2)
        c->row_height = ICON_SIZE + 2 * theme->menu_pad_y - 2;
    if (c->row_height < least) c->row_height = least;
    if (c->row_height < ICON_SIZE + 2) c->row_height = ICON_SIZE + 2;
    icon = theme->menu_icon + 2 * (theme->menu_pad_y > 2 ? theme->menu_pad_y - 1 : 1);
    c->icon_row_height = c->row_height > icon ? c->row_height : icon;
    c->border = POPUP_BORDER + theme->menu_margin;
    /* the arrow does not grow with the space around the text */
    c->arrow = (size + 4 < ICON_SIZE + 2 ? ICON_SIZE + 2 : size + 4) / 4;

    c->bitmap = AllocBitMap(c->width, c->height, GetBitMapAttr(screen->RastPort.BitMap, BMA_DEPTH),
                            BMF_MINPLANES, screen->RastPort.BitMap);
    c->rp.BitMap = c->bitmap;
    if (!c->bitmap) return FALSE;
    measure_font(c);
    c->mixing = tint_possible(screen);
    find_pens(c);
    /* after the pens: these are more important if there are not enough */
    if (theme->bar_pattern[0]) pattern_load(&c->bar_pattern, screen, theme->bar_pattern);
    if (theme->menu_pattern[0]) pattern_load(&c->menu_pattern, screen, theme->menu_pattern);
    if (theme->search_pattern[0]) pattern_load(&c->search_pattern, screen, theme->search_pattern);
    make_tints(c);
    return TRUE;
}

void draw_exit(Canvas *c)
{
    int e;

    if (c->bitmap) {
        WaitBlit();
        FreeBitMap(c->bitmap);
    }
    if (c->pressed) FreeBitMap(c->pressed);
    c->pressed = NULL;
    for (e = 0; e < EL_COUNT; e++) pattern_free(&c->tint[e]);
    pattern_free(&c->bar_pattern);
    pattern_free(&c->menu_pattern);
    pattern_free(&c->search_pattern);
    while (c->held_count > 0)
        ReleasePen(c->screen->ViewPort.ColorMap, c->held[--c->held_count]);
    if (c->own_font) CloseFont(c->font);
    if (c->dri) FreeScreenDrawInfo(c->screen, c->dri);
    c->bitmap = NULL;
    c->own_font = FALSE;
    c->dri = NULL;
}

/**
 * @brief Draw the lines of a frame.
 * @param rp Where to draw.
 * @param b The box.
 * @param upper Pen of the left and the upper line, -1 for none.
 * @param lower Pen of the right and the lower line, -1 for none.
 * @param inset Distance from the edge of the box.
 */
static void draw_lines(struct RastPort *rp, const Box *b, LONG upper, LONG lower, int inset)
{
    int x = b->x + inset, y = b->y + inset, x2 = b->x + b->w - 1 - inset, y2 = b->y + b->h - 1 - inset;

    if (upper >= 0) {
        SetAPen(rp, upper);
        Move(rp, x, y2);
        Draw(rp, x, y);
        Draw(rp, x2, y);
    }
    if (lower >= 0) {
        SetAPen(rp, lower);
        Move(rp, x2, y + 1);
        Draw(rp, x2, y2);
        Draw(rp, x + 1, y2);
    }
}

/**
 * @brief Draw the frame of an element.
 * @param c The canvas.
 * @param rp Where to draw.
 * @param b The box.
 * @param e The element.
 * @param sunken Whether it looks pressed.
 */
static void draw_frame(const Canvas *c, struct RastPort *rp, const Box *b, int e, BOOL sunken)
{
    const LONG *pen = c->pen[e];
    LONG light = pen[COL_LIGHT], light2 = pen[PEN_LIGHT2];
    LONG dark = pen[COL_DARK], dark2 = pen[PEN_DARK2];

    switch (c->theme.look[e].frame) {
    case FRAME_FLAT:
        draw_lines(rp, b, dark, dark, 0);
        break;
    case FRAME_DOUBLE:
        draw_lines(rp, b, sunken ? dark2 : light2, sunken ? light2 : dark2, 1);
        /* fall through */
    case FRAME_RAISED:
        draw_lines(rp, b, sunken ? dark : light, sunken ? light : dark, 0);
        break;
    }
}

/**
 * @brief Fill a box with the colour or the pattern of an element.
 * @param c The canvas.
 * @param rp Where to draw.
 * @param b The box.
 * @param e The element.
 */
static void fill_box(const Canvas *c, struct RastPort *rp, const Box *b, int e)
{
    const Pattern *p;

    /* a row in a translucent menu: small, and the picture behind it is a new one each time */
    if (c->ground && c->ground->bitmap && translucent(c, e) &&
        (e == EL_SELECTED || e == EL_CONTEXT_SELECTED || e == EL_SWITCHER_SELECTED || (e == EL_SEARCH && !c->search_pattern.bitmap)) &&
        tint_copy(c->ground->bitmap, b->x, b->y, rp, b->x, b->y, b->w, b->h, back_color(c, e),
                  c->theme.look[e].opacity))
        return;
    if ((p = pattern_of(c, e))) {
        pattern_fill(p, rp, b->x, b->y, b->w, b->h);
        return;
    }
    SetAPen(rp, c->pen[e][COL_BACK]);
    RectFill(rp, b->x, b->y, b->x + b->w - 1, b->y + b->h - 1);
}

/**
 * @brief Fill a box and draw its frame.
 * @param c The canvas.
 * @param rp Where to draw.
 * @param b The box.
 * @param e The element.
 * @param sunken Whether it looks pressed.
 */
static void draw_box(const Canvas *c, struct RastPort *rp, const Box *b, int e, BOOL sunken)
{
    fill_box(c, rp, b, e);
    draw_frame(c, rp, b, e, sunken);
}

/**
 * @brief Space between the edge of an element and its icon.
 * @param c The canvas.
 * @param e The element.
 * @return A bit less than beside a text.
 */
static int icon_space(const Canvas *c, int e)
{
    int pad = c->theme.look[e].pad_x;

    return pad > 3 ? pad - 2 : 1;
}

/**
 * @brief Size of the icons of an element.
 * @param c The canvas.
 * @param e The element.
 * @return Width and height.
 */
static int icon_size(const Canvas *c, int e)
{
    return e == EL_MENU || e == EL_SELECTED ? c->theme.menu_icon : c->theme.bar_icon;
}

/**
 * @brief Draw an icon at the left of a box and make the box smaller.
 * @param c The canvas.
 * @param rp Where to draw.
 * @param b The box, afterwards the rest for the label.
 * @param app The application or #ICON_MOTIF.
 * @param e The element.
 * @param offset Moves the icon right and down (pressed button).
 */
static void draw_icon(const Canvas *c, struct RastPort *rp, Box *b, int app, int e, int offset)
{
    int size = icon_size(c, e), space = icon_space(c, e), used = space + size;

    /* the bitmap of the bar has no clipping */
    if (b->w < used + 2) return;
    icons_draw(rp, b->x + space + offset, b->y + (b->h - size) / 2 + offset, size, app,
               icon_back(c, e));
    used += ICON_GAP - c->theme.look[e].pad_x;
    b->x += used;
    b->w -= used;
}

/**
 * @brief Set the style of an element for texts.
 *
 * Bold and italic texts reach beyond the length that the system computes, and
 * the effects do anyway.
 *
 * @param c The canvas.
 * @param rp Where to draw.
 * @param e The element.
 * @param[out] left How much more room is needed on the left side.
 * @return The same for both sides together.
 */
static int set_style(const Canvas *c, struct RastPort *rp, int e, int *left)
{
    int style = c->theme.look[e].style, above = c->font->tf_Baseline;
    int extra = 0, below = c->font->tf_YSize - above;

    *left = 0;
    SetSoftStyle(rp, (style & STYLE_BOLD ? FSF_BOLD : 0) | (style & STYLE_ITALIC ? FSF_ITALIC : 0),
                 AskSoftStyle(rp));
    if (style & STYLE_BOLD) extra++;
    if (style & STYLE_ITALIC) {
        *left = below / 2;
        extra += *left + above / 2 + 1;
    }
    if (style & STYLE_OUTLINE) {
        ++*left;
        extra += 2;
    } else if (style & STYLE_SHADOW) {
        extra++;
    }
    return extra;
}

/**
 * @brief Width of a text.
 * @param c The canvas.
 * @param e The element, for the style.
 * @param text The text.
 * @return The width with everything that belongs to the style.
 */
static int text_width(Canvas *c, int e, const char *text)
{
    int left, extra = set_style(c, &c->rp, e, &left);

    return TextLength(&c->rp, text, strlen(text)) + extra;
}

/**
 * @brief Width of a text in a menu, whether its row is selected or not.
 * @param c The canvas.
 * @param e #EL_MENU or #EL_CONTEXT.
 * @param text The text.
 * @return The width.
 */
static int row_text_width(Canvas *c, int e, const char *text)
{
    int width = text_width(c, e, text);
    int other = text_width(c, e == EL_MENU ? EL_SELECTED : EL_CONTEXT_SELECTED, text);

    return width > other ? width : other;
}

/**
 * @brief Draw a text into a box, cut with "..." if it is too long.
 * @param c The canvas, for the font.
 * @param rp Where to draw.
 * @param b The box.
 * @param text The text.
 * @param e The element.
 * @param center Whether it is centred, else it starts at the left.
 * @param offset Moves the text right and down (pressed button).
 */
static void draw_label(const Canvas *c, struct RastPort *rp, const Box *b, const char *text, int e,
                       BOOL center, int offset)
{
    /* where the text is drawn for an effect */
    static const signed char around[8][2] = {
        { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 1, 0 }, { -1, 1 }, { 0, 1 }, { 1, 1 }
    };
    struct TextFont *font = c->font;
    struct TextExtent te;
    int style = c->theme.look[e].style, pad = c->theme.look[e].pad_x;
    int left, room = b->w - 2 * pad - set_style(c, rp, e, &left);
    int len = strlen(text), dots = 0, width, x, y, i;
    int top = (b->h - c->ink_height) / 2 - c->ink_top, most = b->h - font->tf_YSize;

    /* centre the capitals, but keep all lines of the font inside: there is no clipping */
    if (style & (STYLE_SHADOW | STYLE_OUTLINE)) most -= 1 + offset;
    if (top > most) top = most;
    if (top < (style & STYLE_OUTLINE ? 1 : 0)) top = style & STYLE_OUTLINE ? 1 : 0;
    if (room <= 0) return;
    width = TextLength(rp, text, len);
    if (width > room) {
        dots = TextLength(rp, "...", 3);
        if (dots > room) dots = 0;
        len = TextFit(rp, text, len, &te, NULL, 1, room - dots, font->tf_YSize);
        width = room;
    }
    x = b->x + pad + left + (center ? (room - width) / 2 : 0) + offset;
    y = b->y + top + font->tf_Baseline + offset;
    SetDrMd(rp, JAM1);
    /* the shadow is the last place of the outline, the text itself comes after both */
    i = style & STYLE_OUTLINE ? 0 : style & STYLE_SHADOW ? 7 : 8;
    SetAPen(rp, c->pen[e][i < 8 ? COL_EFFECT : COL_TEXT]);
    for (; i <= 8; i++) {
        if (i == 8) SetAPen(rp, c->pen[e][COL_TEXT]);
        Move(rp, x + (i < 8 ? around[i][0] : 0), y + (i < 8 ? around[i][1] : 0));
        Text(rp, text, len);
        if (dots) Text(rp, "...", 3);
    }
}

/**
 * @brief Width of a button that only has an icon.
 * @param c The canvas.
 * @param e The element.
 * @return The width: about square, but with room for the icon.
 */
static int icon_button_width(const Canvas *c, int e)
{
    int width = c->theme.bar_icon + 2 * icon_space(c, e);

    return width < c->button_height + 5 ? c->button_height + 5 : width;
}

int draw_start_width(Canvas *c, int content)
{
    int pad = c->theme.look[EL_START].pad_x, width = text_width(c, EL_START, S(MSG_START));

    if (content == CONTENT_ICONS) return icon_button_width(c, EL_START);
    if (content == CONTENT_TEXT) return width + 4 * pad;
    return icon_space(c, EL_START) + c->theme.bar_icon + ICON_GAP + width + pad + 2;
}

int draw_button_width(const Canvas *c, int chars, int content)
{
    if (content == CONTENT_ICONS) return icon_button_width(c, EL_BUTTON);
    /* with the usual space this is the width without a theme */
    return chars * c->font->tf_XSize + (content == CONTENT_BOTH ? c->theme.bar_icon : 0) +
           2 * (c->theme.look[EL_BUTTON].pad_x - 6);
}

int draw_clock_width(Canvas *c, const char *text)
{
    int left, digit = 0, w;
    int width = 2 * c->theme.look[EL_CLOCK].pad_x + set_style(c, &c->rp, EL_CLOCK, &left);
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
 * @brief Make a button brighter on screens without a suitable colour.
 *
 * Every other dot gets the bright colour, as in Windows 95.
 *
 * @param c The canvas.
 * @param rp Where to draw.
 * @param b The button.
 */
static void draw_dither(Canvas *c, struct RastPort *rp, const Box *b)
{
    static const UWORD dots[2] = { 0x5555, 0xAAAA };

    SetAfPt(rp, (UWORD *)dots, 1);
    SetDrMd(rp, JAM1);
    SetAPen(rp, c->pen[EL_ACTIVE][COL_LIGHT]);
    RectFill(rp, b->x + 1, b->y + 1, b->x + b->w - 2, b->y + b->h - 2);
    SetAfPt(rp, NULL, 0);
}

/**
 * @brief Draw icon and text of a button.
 * @param c The canvas.
 * @param rp Where to draw.
 * @param b The button.
 * @param content What it shows, enum ButtonContent.
 * @param app The application or #ICON_MOTIF.
 * @param text The text.
 * @param e The element.
 * @param center Whether a text without an icon is centred.
 * @param down Whether the button is pressed.
 */
static void draw_content(Canvas *c, struct RastPort *rp, const Box *b, int content, int app, const char *text, int e,
                         BOOL center, BOOL down)
{
    int size = c->theme.bar_icon;
    Box rest = *b;

    if (content == CONTENT_ICONS) {
        /* the bitmap has no clipping */
        if (b->w > size + 2)
            icons_draw(rp, b->x + (b->w - size) / 2 + down, b->y + (b->h - size) / 2 + down, size, app,
                       icon_back(c, e));
        return;
    }
    if (content == CONTENT_BOTH) draw_icon(c, rp, &rest, app, e, down);
    draw_label(c, rp, &rest, text, e, center && content == CONTENT_TEXT, down);
}

/**
 * @brief Fill the dots of a mask.
 * @param rp Where to draw.
 * @param x Left edge of the mask.
 * @param y Its upper edge.
 * @param mask The mask.
 * @param height Its number of rows.
 * @param pen The colour.
 */
static void fill_mask(struct RastPort *rp, int x, int y, const BadgeMask mask, int height, LONG pen)
{
    int row, from, to;

    SetAPen(rp, pen);
    for (row = 0; row < height; row++) {
        ULONG bits = mask[row];

        /* neighbours together: single dots would take long */
        for (from = 0; bits; from = to) {
            for (; !(bits & 0x80000000UL); from++) bits <<= 1;
            for (to = from; bits & 0x80000000UL; to++) bits <<= 1;
            RectFill(rp, x + from, y + row, x + to - 1, y + row);
        }
    }
}

/**
 * @brief Draw the number of windows on a button.
 *
 * Colours that the theme leaves open are those of the button the other way
 * round, so the number can be read on any icon.
 *
 * @param c The canvas.
 * @param rp Where to draw.
 * @param x Its left edge.
 * @param y Its upper edge.
 * @param badge Its picture.
 * @param e The element of the button.
 */
static void draw_badge(const Canvas *c, struct RastPort *rp, int x, int y, const Badge *badge, int e)
{
    const ThemeLook *look = &c->theme.look[EL_BADGE];
    const LONG *own = c->pen[EL_BADGE], *button = c->pen[e];
    BOOL empty = look->color[COL_BACK] == THEME_NONE;
    LONG text = own[COL_TEXT], effect = own[COL_EFFECT], light = own[COL_LIGHT], dark = own[COL_DARK];
    int h = badge->height;

    if (look->color[COL_TEXT] == THEME_SCREEN) text = button[empty ? COL_TEXT : COL_BACK];
    if (look->color[COL_EFFECT] == THEME_SCREEN) effect = button[empty ? COL_BACK : COL_TEXT];
    /* around the area this looks like a gap between it and the icon */
    if (look->color[COL_DARK] == THEME_SCREEN && look->frame == FRAME_FLAT) dark = button[COL_BACK];
    if (look->frame == FRAME_FLAT) light = dark;
    SetDrMd(rp, JAM1);
    if (!empty)
        fill_mask(rp, x, y, badge->area, h, look->color[COL_BACK] == THEME_SCREEN ? button[COL_TEXT] : own[COL_BACK]);
    fill_mask(rp, x, y, badge->light, h, light);
    fill_mask(rp, x, y, badge->dark, h, dark);
    fill_mask(rp, x, y, badge->effect, h, effect);
    fill_mask(rp, x, y, badge->text, h, text);
}

/**
 * @brief Draw a quick launch button.
 * @param c The canvas.
 * @param rp Where to draw.
 * @param b The button.
 * @param inner The part of it that has the icon in its middle.
 * @param app The application.
 * @param down Whether it is pressed.
 */
static void draw_quick(const Canvas *c, struct RastPort *rp, const Box *b, const Box *inner, int app,
                       BOOL down)
{
    int size = c->theme.bar_icon;

    /* without a look of its own only a pressed one has an area and a frame */
    if (c->theme.look[EL_QUICK].color[COL_BACK] != THEME_NONE) fill_box(c, rp, b, EL_QUICK);
    else if (down) fill_box(c, rp, b, EL_BAR);
    draw_frame(c, rp, b, down && c->theme.look[EL_QUICK].frame == FRAME_NONE ? EL_BAR : EL_QUICK, down);
    if (b->w > size) icons_draw(rp, inner->x + (inner->w - size) / 2 + down, inner->y + (inner->h - size) / 2 + down,
                                size, app, icon_back(c, EL_QUICK));
}

/**
 * @brief Draw the mark of an application that has windows, at the lower edge of its button.
 *
 * It uses the room between the contents and the frame, which is as wide as the
 * widest of all buttons, so the mark does not move when a window becomes active.
 *
 * @param c The canvas.
 * @param rp Where to draw.
 * @param b The button.
 * @param content What it shows, enum ButtonContent.
 * @param e The element of the button.
 */
static void draw_marker(const Canvas *c, struct RastPort *rp, const Box *b, int content, int e)
{
    static const UBYTE elements[] = { EL_BUTTON, EL_ACTIVE, EL_HIDDEN, EL_ALERT };
    int used = content == CONTENT_TEXT ? c->font->tf_YSize : c->theme.bar_icon;
    int size = c->theme.marker_size, edge = 0, room, x, y, i;

    for (i = 0; i < 4; i++) {
        int frame = c->theme.look[elements[i]].frame, width = frame == FRAME_DOUBLE ? 2 : frame != FRAME_NONE;

        if (width > edge) edge = width;
    }
    room = b->h - ((b->h - MARKER_LIFT - used) / 2 + used) - edge;
    if (size > room) size = room;
    if (size < 1) size = 1;
    SetDrMd(rp, JAM1);
    SetAPen(rp, c->theme.look[EL_MARKER].color[COL_BACK] == THEME_SCREEN ? c->pen[e][COL_TEXT] :
                c->pen[EL_MARKER][COL_BACK]);
    y = b->y + b->h - edge - size;
    if (c->theme.marker == MARKER_LINE) {
        RectFill(rp, b->x + edge + 1, y, b->x + b->w - edge - 2, y + size - 1);
        return;
    }
    if (size > b->w) return;
    x = b->x + (b->w - size) / 2;
    for (i = 0; i < size; i++) {
        int dy = 2 * i + 1 - size, from = 0;

        while ((2 * from + 1 - size) * (2 * from + 1 - size) + dy * dy > size * size) from++;
        RectFill(rp, x + from, y + i, x + size - 1 - from, y + i);
    }
}

int draw_window_icon(const BarState *s, const WinEntry *entry)
{
    if (entry->app >= 0) return entry->app;
    if (!entry->picture || (entry->picture <= ICON_PROGRAM(0) && !s->programs)) return ICON_MOTIF(MOTIF_WINDOW);
    return entry->picture;
}

/**
 * @brief Draw the button of a window or of several ones.
 *
 * It looks like the active window if that is one of them, and like a hidden one
 * only if all are hidden. Without a window it is a quick launch button.
 *
 * @param c The canvas.
 * @param rp Where to draw.
 * @param b The button.
 * @param k Its number.
 * @param s What the bar shows.
 * @param down Whether the button is pressed.
 */
static void draw_window_button(Canvas *c, struct RastPort *rp, const Box *b, int k, const BarState *s, BOOL down)
{
    const WinEntry *entry = &s->windows.entry[s->groups.first[k]];
    BOOL number = s->groups.size[k] > 1 && c->theme.badge_visible;
    BOOL active = FALSE, hidden = TRUE, urgent = FALSE, flat;
    int count = s->groups.size[k], size = c->theme.bar_icon;
    int frame, e, i;
    Box rest = *b;
    Badge badge;
    BOOL marked = s->merged && c->theme.marker != MARKER_NONE;

    /* all contents at the same height, with or without a mark */
    if (marked) rest.h -= MARKER_LIFT;
    if (!count) {
        draw_quick(c, rp, b, &rest, s->groups.app[k], down);
        return;
    }
    for (i = 0; i < count; i++) {
        if (entry[i].id == s->current && !entry[i].hidden) active = TRUE;
        if (!entry[i].hidden) hidden = FALSE;
        if (entry[i].urgent) urgent = TRUE;
    }
    flat = hidden && !down;
    e = frame = active ? EL_ACTIVE : flat ? EL_HIDDEN : EL_BUTTON;
    if (urgent && s->flash && !active) e = EL_ALERT;
    fill_box(c, rp, b, e);
    draw_frame(c, rp, b, flat ? frame : e, down || active);
    if (active && c->dither) draw_dither(c, rp, b);
    if (number) badge_make(&badge, count, size >= 24, &c->theme);
    /* without an icon the number stands at the right */
    if (number && s->content == CONTENT_TEXT) rest.w -= badge.width + 2;
    if (marked) draw_marker(c, rp, b, s->content, e);
    draw_content(c, rp, &rest, s->content, draw_window_icon(s, entry), s->label[k], e, FALSE, down);
    /* the frame stays free */
    if (number && b->w > badge.width + 4 && b->h > badge.height + 2) {
        int x = b->x + (s->content == CONTENT_TEXT ? b->w - 4 :
                        (s->content == CONTENT_BOTH ? icon_space(c, e) : (b->w - size) / 2) + size + 1) -
                badge.width + down;
        int y = b->y + (s->content == CONTENT_TEXT ? (rest.h + badge.height) / 2 : (rest.h + size) / 2 + 1) -
                badge.height + down;

        if (y > b->y + b->h - 1 - badge.height) y = b->y + b->h - 1 - badge.height;
        if (x > b->x + b->w - 1 - badge.width) x = b->x + b->w - 1 - badge.width;
        if (x < b->x + 1) x = b->x + 1;
        draw_badge(c, rp, x, y, &badge, e);
    }
}

const Box *draw_targets(const Layout *l, const BarState *s, int *count)
{
    int n = s->groups.fixed;

    if (!s->merged) {
        *count = l->quick_count;
        return l->quick;
    }
    if (n > l->count) n = l->count;
    *count = n > QUICK_MAX ? QUICK_MAX : n;
    return l->button;
}

void draw_pressed(Canvas *c, const Layout *l, const BarState *s)
{
    int n, width, i;
    const Box *box = draw_targets(l, s, &n);
    struct RastPort rp;

    width = n ? box[n - 1].x + box[n - 1].w : 0;
    /* buttons of windows have probably changed, else the bar would not be drawn */
    if (!s->merged && n == c->pressed_count && !memcmp(c->pressed_box, box, n * sizeof(Box))) return;
    if (width > c->pressed_width) {
        if (c->pressed) {
            WaitBlit();
            FreeBitMap(c->pressed);
        }
        c->pressed = AllocBitMap(width, c->height, GetBitMapAttr(c->bitmap, BMA_DEPTH), BMF_MINPLANES,
                                 c->bitmap);
        c->pressed_width = c->pressed ? width : 0;
    }
    if (!c->pressed) return;
    c->pressed_count = s->merged ? -1 : n;
    memcpy(c->pressed_box, box, n * sizeof(Box));
    InitRastPort(&rp);
    rp.BitMap = c->pressed;
    SetFont(&rp, c->font);
    c->ground = NULL;
    for (i = 0; i < n; i++) {
        if (s->merged) draw_window_button(c, &rp, &box[i], i, s, TRUE);
        else draw_quick(c, &rp, &box[i], &box[i], s->quick[i], TRUE);
    }
}

void draw_bar(Canvas *c, struct Window *win, const Layout *l, const BarState *s)
{
    const LONG *pen = c->pen[EL_BAR];
    BOOL down = s->menu || s->pressed == LAYOUT_START;
    int i;
    Box all = { 0, 0, c->width, c->height };

    c->ground = NULL;
    /* the bar with a bright line at its upper edge */
    fill_box(c, &c->rp, &all, EL_BAR);
    SetAPen(&c->rp, pen[COL_LIGHT]);
    Move(&c->rp, 0, 0);
    Draw(&c->rp, c->width - 1, 0);
    /* it ends before the edge of the screen */
    if (win->LeftEdge > 0) {
        Move(&c->rp, 0, 0);
        Draw(&c->rp, 0, c->height - 1);
    }
    if (win->LeftEdge + c->width < c->screen->Width) {
        SetAPen(&c->rp, pen[COL_DARK]);
        Move(&c->rp, c->width - 1, 1);
        Draw(&c->rp, c->width - 1, c->height - 1);
    }

    draw_box(c, &c->rp, &l->start, EL_START, down);
    draw_content(c, &c->rp, &l->start, s->content, ICON_MOTIF(MOTIF_START), S(MSG_START), EL_START, TRUE,
                 down);

    /* a groove at the end */
    for (i = 0; i < l->quick_count; i++)
        draw_quick(c, &c->rp, &l->quick[i], &l->quick[i], s->quick[i], s->pressed == LAYOUT_QUICK - i);
    if (i > 0) {
        const Box *b = &l->quick[i - 1];
        int x = b->x + b->w + 2;

        SetAPen(&c->rp, pen[COL_DARK]);
        RectFill(&c->rp, x, b->y + 1, x, b->y + b->h - 2);
        SetAPen(&c->rp, pen[COL_LIGHT]);
        RectFill(&c->rp, x + 1, b->y + 1, x + 1, b->y + b->h - 2);
    }

    for (i = 0; i < l->count; i++)
        draw_window_button(c, &c->rp, &l->button[i], i, s, s->pressed == i);

    /* symbols and clock share an area */
    if (l->area.w > 0) draw_box(c, &c->rp, &l->area, EL_CLOCK, TRUE);
    for (i = 0; i < l->tray_count; i++) {
        const Symbol *symbol = s->tray->symbol[i];
        const Box *b = &l->tray[i];
        int size = c->theme.symbol_size;
        int x = b->x + (b->w - size) / 2, y = b->y + (b->h - size) / 2;
        int back = icon_back(c, EL_CLOCK);

        down = s->pressed == LAYOUT_TRAY - i;
        if (symbol->has_pixels)
            icons_draw_pixels(&c->rp, x + down, y + down, size, symbol->pixels, symbol->size, back);
        else icons_draw(&c->rp, x + down, y + down, size, ICON_MOTIF(MOTIF_WINDOW), back);
    }
    if (l->clock.w > 0) draw_label(c, &c->rp, &l->clock, s->clock, EL_CLOCK, TRUE, 0);
    BltBitMapRastPort(c->bitmap, 0, 0, win->RPort, 0, 0, c->width, c->height, 0xC0);
}

int draw_popup_width(Canvas *c, const char *text, int element, BOOL icon)
{
    /* the arrow is about as wide as half a row */
    return row_text_width(c, element, text) + 4 * c->theme.look[element].pad_x + 2 * c->arrow +
           (icon ? icon_size(c, element) + ICON_GAP : 0) + 2 * c->border;
}

int draw_tip_width(Canvas *c, const char *text)
{
    return text_width(c, EL_HINT, text) + 2 * (c->theme.look[EL_HINT].pad_x + c->border);
}

void draw_tip(Canvas *c, struct Window *win, const char *text)
{
    Box b;

    b.x = b.y = c->border;
    b.w = win->Width - 2 * c->border;
    b.h = win->Height - 2 * c->border;
    draw_label(c, win->RPort, &b, text, EL_HINT, FALSE, 0);
}

void draw_popup_ground(Canvas *c, struct RastPort *rp, int width, int height, int element)
{
    Box b = { 0, 0, width, height };

    c->ground = NULL;
    fill_box(c, rp, &b, element);
}

void draw_popup_frame(Canvas *c, struct Window *win, int element)
{
    Box b = { 0, 0, win->Width, win->Height };

    c->ground = (const Pattern *)win->UserData;
    SetFont(win->RPort, c->font);
    draw_box(c, win->RPort, &b, element, FALSE);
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

int draw_mark_width(const Canvas *c)
{
    return c->ink_height + 2 + ICON_GAP;
}

/**
 * @brief Draw the mark of a window in a row and make the row smaller.
 *
 * It is a small window; the active one is filled, of a hidden one only the
 * lower edge is left.
 *
 * @param c The canvas.
 * @param rp Where to draw.
 * @param b The row, afterwards the rest for the label.
 * @param e Its element.
 * @param flags #ROW_HIDDEN, #ROW_CURRENT.
 */
static void draw_mark(const Canvas *c, struct RastPort *rp, Box *b, int e, int flags)
{
    int h = c->ink_height, w = h + 2, x = b->x + c->theme.look[e].pad_x, y = b->y + (b->h - h) / 2;

    SetDrMd(rp, JAM1);
    SetAPen(rp, c->pen[e][COL_TEXT]);
    if (flags & ROW_HIDDEN) {
        RectFill(rp, x, y + h - 2, x + w - 1, y + h - 1);
    } else if (flags & ROW_CURRENT) {
        RectFill(rp, x, y, x + w - 1, y + h - 1);
    } else {
        RectFill(rp, x, y, x + w - 1, y + 1);
        Move(rp, x, y + 2);
        Draw(rp, x, y + h - 1);
        Draw(rp, x + w - 1, y + h - 1);
        Draw(rp, x + w - 1, y + 2);
    }
    b->x += w + ICON_GAP;
    b->w -= w + ICON_GAP;
}

void draw_popup_row(Canvas *c, struct Window *win, int row, const char *text, int app,
                    int flags)
{
    struct RastPort *rp = win->RPort;
    BOOL active = (flags & ROW_ACTIVE) && !(flags & ROW_DISABLED);
    int e = flags & ROW_PLAIN ? EL_CONTEXT : EL_MENU, pad = c->theme.look[e].pad_x;
    Box b;

    c->ground = (const Pattern *)win->UserData;
    b.h = flags & ROW_ICONS ? c->icon_row_height : c->row_height;
    b.x = c->border;
    b.y = c->border + row * b.h;
    b.w = win->Width - 2 * c->border;
    if (flags & ROW_SEPARATOR) {
        SetAPen(rp, c->pen[e][COL_DARK]);
        RectFill(rp, b.x, b.y, b.x + b.w - 1, b.y);
        SetAPen(rp, c->pen[e][COL_LIGHT]);
        RectFill(rp, b.x, b.y + 1, b.x + b.w - 1, b.y + 1);
        b.y += 2;
        b.h -= 2;
    }
    if (active) e = flags & ROW_PLAIN ? EL_CONTEXT_SELECTED : EL_SELECTED;
    else if (flags & ROW_ALERT) e = EL_ALERT;
    fill_box(c, rp, &b, e);
    if (flags & ROW_WINDOW) draw_mark(c, rp, &b, e, flags);
    if (app != NO_ICON) draw_icon(c, rp, &b, app, e, 0);
    if (flags & ROW_SUBMENU) {
        SetAPen(rp, c->pen[e][COL_TEXT]);
        draw_arrow(rp, b.x + b.w - pad - c->arrow, b.y + b.h / 2, c->arrow, ROW_SUBMENU);
        b.w -= 2 * c->arrow + pad;
    } else if (flags & (ROW_UP | ROW_DOWN)) {
        SetAPen(rp, c->pen[e][COL_TEXT]);
        draw_arrow(rp, b.x + b.w / 2, b.y + b.h / 2, c->arrow, flags);
    }
    /* on a pattern the dots would be visible beside the text */
    if ((flags & ROW_DISABLED) && pattern_of(c, e)) {
        LONG normal = c->pen[e][COL_TEXT];

        if (c->pen[e][PEN_FAINT] >= 0) c->pen[e][COL_TEXT] = c->pen[e][PEN_FAINT];
        draw_label(c, rp, &b, text, e, FALSE, 0);
        c->pen[e][COL_TEXT] = normal;
        return;
    }
    draw_label(c, rp, &b, text, e, FALSE, 0);
    if (flags & ROW_DISABLED) {
        /* every fourth dot in the background colour, like Intuition's menus */
        static const UWORD ghost[2] = { 0x8888, 0x2222 };

        SetAfPt(rp, (UWORD *)ghost, 1);
        SetDrMd(rp, JAM1);
        SetAPen(rp, c->pen[e][COL_BACK]);
        RectFill(rp, c->border, b.y, win->Width - c->border - 1, b.y + b.h - 1);
        SetAfPt(rp, NULL, 0);
    }
}

int draw_switch_width(Canvas *c, const char *text)
{
    return draw_mark_width(c) + text_width(c, EL_SWITCHER, text) + 2 * c->theme.look[EL_SWITCHER].pad_x;
}

void draw_switch_icon(Canvas *c, struct Window *win, const Box *place, int icon, int flags)
{
    struct RastPort *rp = win->RPort;
    int e = flags & ROW_ACTIVE ? EL_SWITCHER_SELECTED : flags & ROW_ALERT ? EL_ALERT : EL_SWITCHER;
    int space = (place->w - SWITCH_ICON) / 2;
    Box b = *place;

    b.x += c->border;
    b.y += c->border;
    c->ground = (const Pattern *)win->UserData;
    fill_box(c, rp, &b, e);
    if (flags & ROW_HIDDEN) draw_frame(c, rp, &b, EL_HIDDEN, FALSE);
    else if (e != EL_SWITCHER) draw_frame(c, rp, &b, e, FALSE);
    icons_draw(rp, b.x + space, b.y + space, SWITCH_ICON, icon, icon_back(c, e));
}

void draw_switch_title(Canvas *c, struct Window *win, const Box *place, const char *text, int flags)
{
    struct RastPort *rp = win->RPort;
    int width = draw_switch_width(c, text);
    Box b = *place;

    b.x += c->border;
    b.y += c->border;
    c->ground = (const Pattern *)win->UserData;
    fill_box(c, rp, &b, EL_SWITCHER);
    if (width < b.w) {
        b.x += (b.w - width) / 2;
        b.w = width;
    }
    draw_mark(c, rp, &b, EL_SWITCHER, flags);
    draw_label(c, rp, &b, text, EL_SWITCHER, FALSE, 0);
}

void draw_search_field(Canvas *c, struct Window *win, const char *text, int cursor, int height)
{
    struct RastPort *rp = win->RPort;
    int line = c->font->tf_YSize, gap = (height - line - 4) / 2, pad = c->theme.look[EL_SEARCH].pad_x;
    int room, end, x, top, left;
    char part[FIELD_MAX + 1];
    Box b;

    if (gap > 2) gap = 2;
    if (gap < 0) gap = 0;
    c->ground = (const Pattern *)win->UserData;
    b.x = c->border + 2;
    b.y = c->border + gap;
    b.w = win->Width - 2 * b.x;
    b.h = height - 2 * gap;
    draw_box(c, rp, &b, EL_SEARCH, TRUE);
    b.x += 2;       /* the frame, if there is no space beside the text */
    b.w -= 4;
    room = b.w - 2 * pad;

    /* leave out what does not fit: first before the cursor, then at the end */
    part[0] = 0;
    strncat(part, text, cursor);
    while (cursor && text_width(c, EL_SEARCH, part) > room) {
        memmove(part, part + 1, cursor--);
        text++;
    }
    part[0] = 0;
    strncat(part, text, FIELD_MAX);
    for (end = strlen(part); end > cursor && text_width(c, EL_SEARCH, part) > room; ) part[--end] = 0;
    draw_label(c, rp, &b, part, EL_SEARCH, FALSE, 0);

    set_style(c, rp, EL_SEARCH, &left);
    /* behind the text there is room for a space, inside the letters are close */
    x = b.x + pad + left + TextLength(rp, part, cursor) + (cursor == end ? 1 : -1);
    if (line > b.h - 4) line = b.h - 4;
    top = b.y + (b.h - line) / 2;
    if (x > b.x + b.w - 1) x = b.x + b.w - 1;
    SetAPen(rp, c->pen[EL_SEARCH][COL_CURSOR]);
    RectFill(rp, x, top, x, top + line - 1);
}

int draw_calendar_width(Canvas *c, const char *const *weekdays, const char *const *months)
{
    int pad = c->theme.look[EL_MENU].pad_x, cell = row_text_width(c, EL_MENU, "88"), name = 0, i, w;

    for (i = 0; i < 7; i++) {
        w = row_text_width(c, EL_MENU, weekdays[i]);
        if (w > cell) cell = w;
    }
    for (i = 0; i < 12; i++) {
        w = row_text_width(c, EL_MENU, months[i]);
        if (w > name) name = w;
    }
    cell += 2 * pad;
    /* the name has the five cells between the arrows */
    name += row_text_width(c, EL_MENU, " 8888") + 2 * pad;
    if (5 * cell < name) cell = (name + 4) / 5;
    w = 7 * cell + 2 * c->border;
    return w > c->screen->Width ? c->screen->Width : w;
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
    b->w = (win->Width - 2 * c->border) / 7;
    b->h = c->row_height;
    b->x = c->border + column * b->w;
    b->y = c->border + row * b->h;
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
    struct RastPort *rp = win->RPort;
    int i;

    c->ground = (const Pattern *)win->UserData;
    for (i = 0; i < 3; i++) {
        static const struct {
            CalendarPart part;  /* the part */
            int column;         /* its first cell */
            int cells;          /* its width in cells */
        } parts[3] = { { CAL_PREVIOUS, 0, 1 }, { CAL_TITLE, 1, 5 }, { CAL_NEXT, 6, 1 } };
        BOOL active = v->hover == parts[i].part;
        int e = active ? EL_SELECTED : EL_MENU;
        Box b;

        calendar_cell(c, win, parts[i].column, 0, &b);
        b.w *= parts[i].cells;
        fill_box(c, rp, &b, e);
        if (parts[i].part == CAL_TITLE) {
            draw_label(c, rp, &b, v->title, e, TRUE, 0);
        } else {
            SetAPen(rp, c->pen[e][COL_TEXT]);
            draw_arrow(rp, b.x + b.w / 2, b.y + b.h / 2, c->arrow,
                       parts[i].part == CAL_NEXT ? ROW_SUBMENU : ROW_LEFT);
        }
    }
}

void draw_calendar(Canvas *c, struct Window *win, const CalendarView *v)
{
    struct RastPort *rp = win->RPort;
    int i;
    Box b;

    c->ground = (const Pattern *)win->UserData;
    draw_calendar_title(c, win, v);
    for (i = 0; i < 7 * (CAL_ROWS - 1); i++) {
        int day = i - 7 - v->first + 1;
        BOOL mark = i >= 7 && v->today && day == v->today;
        const char *text = "";
        char digits[3];

        calendar_cell(c, win, i % 7, 1 + i / 7, &b);
        fill_box(c, rp, &b, mark ? EL_SELECTED : EL_MENU);
        if (i < 7) {
            text = v->weekday[i];
        } else if (day >= 1 && day <= v->days) {
            char *d = digits;

            if (day >= 10) *d++ = '0' + day / 10;
            *d++ = '0' + day % 10;
            *d = 0;
            text = digits;
        }
        draw_label(c, rp, &b, text, mark ? EL_SELECTED : EL_MENU, TRUE, 0);
    }
    /* a line below the weekdays */
    calendar_cell(c, win, 0, 1, &b);
    SetAPen(rp, c->pen[EL_MENU][COL_DARK]);
    RectFill(rp, b.x, b.y + b.h - 2, b.x + 7 * b.w - 1, b.y + b.h - 2);
    SetAPen(rp, c->pen[EL_MENU][COL_LIGHT]);
    RectFill(rp, b.x, b.y + b.h - 1, b.x + 7 * b.w - 1, b.y + b.h - 1);
}
