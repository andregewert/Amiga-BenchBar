/**
 * @file about.c
 * @brief The page "About" of BenchBarPrefs: icon, name, version, copyright.
 *
 * The contents are drawn by a hook of space.gadget. It may run in the task of
 * input.device (when the window is resized), so all that needs the disk is
 * loaded before by about_open(). The gadget is at least as large as the
 * contents, so nothing has to be clipped.
 */
#include <exec/types.h>
#include <diskfont/diskfont.h>
#include <gadgets/space.h>
#include <graphics/text.h>
#include <graphics/view.h>
#include <intuition/gadgetclass.h>
#include <intuition/imageclass.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <utility/hooks.h>
#include <workbench/icon.h>
#include <workbench/workbench.h>

#include <proto/diskfont.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/icon.h>
#include <proto/intuition.h>
#include <proto/space.h>
#include <proto/utility.h>

#include <string.h>

#include "about.h"
#include "locale.h"

#define NAME      "BenchBar"                        /**< the title */
#define COPYRIGHT "\251 2026 Andr\351 Gewert"       /**< copyright line (ISO-8859-1) */
#define CONTACT   "www.ubergeek.de - agewert@ubergeek.de"   /**< first line below the groove */
#define TITLE_RGB 0x0a2a8a      /**< colour of the title */
#define MARGIN    14            /**< border to the contents */
#define GAP       12            /**< icon to text, between the blocks */
#define TITLE_GAP 4             /**< below the title */
#define HEAD      3             /**< lines of the head below the title */
#define LINES     5             /**< lines in all */

struct GfxBase *GfxBase = NULL;         /**< graphics.library */
struct Library *IconBase = NULL;        /**< icon.library or NULL */
struct Library *DiskfontBase = NULL;    /**< diskfont.library or NULL */

static struct Screen *screen;       /**< the screen, locked */
static struct DrawInfo *dri;        /**< its DrawInfo; NULL: nothing is drawn */
static struct DiskObject *icon;     /**< the icon or NULL */
static struct TextFont *big;        /**< font of the title, NULL: that of the screen in bold */
static LONG pen_ground;             /**< obtained pen of the background or -1 */
static LONG pen_title;              /**< obtained pen of the title or -1 */
static WORD icon_width;             /**< width of the icon, 0 without */
static WORD icon_height;            /**< its height */
static WORD text_width;             /**< width of the longest line of the head */
static WORD line_height;            /**< height of a line */
static WORD min_width;              /**< width of everything with border */
static char version_text[64];       /**< the line with the version */
static const char *lines[LINES];    /**< the lines below the title */

/**
 * @brief Obtain the pen nearest to a colour.
 * @param rgb The colour, 0xRRGGBB.
 * @return The pen or -1.
 */
static LONG obtain(ULONG rgb)
{
    return ObtainBestPen(screen->ViewPort.ColorMap, (rgb >> 16 & 255) * 0x01010101UL,
                         (rgb >> 8 & 255) * 0x01010101UL, (rgb & 255) * 0x01010101UL,
                         OBP_Precision, PRECISION_IMAGE, TAG_DONE);
}

/**
 * @brief The colour of the ground: halfway between that of windows and SHINEPEN.
 * @return The colour, 0xRRGGBB.
 */
static ULONG light_grey(void)
{
    ULONG a[3], b[3], rgb = 0;
    int i;

    GetRGB32(screen->ViewPort.ColorMap, dri->dri_Pens[BACKGROUNDPEN], 1, a);
    GetRGB32(screen->ViewPort.ColorMap, dri->dri_Pens[SHINEPEN], 1, b);
    for (i = 0; i < 3; i++) rgb = rgb << 8 | ((a[i] >> 25) + (b[i] >> 25));
    return rgb;
}

/**
 * @brief Open a large font for the title that need not be scaled.
 * @return The font of the screen or Helvetica in 24, 18 or 15 pixels, or NULL.
 */
static struct TextFont *title_font(void)
{
    static const UWORD sizes[] = { 24, 18, 15 };
    STRPTR names[2];
    int n, i;

    if (!DiskfontBase) return NULL;
    names[0] = screen->Font->ta_Name;
    names[1] = (STRPTR)"helvetica.font";
    for (n = 0; n < 2; n++) {
        for (i = 0; i < 3; i++) {
            struct TextAttr attr = { names[n], sizes[i], FS_NORMAL, FPF_DESIGNED };
            struct TextFont *f = OpenDiskFont(&attr);

            if (!f) continue;
            if (f->tf_YSize == sizes[i] && (f->tf_Flags & FPF_DESIGNED)) return f;
            CloseFont(f);
        }
    }
    return NULL;
}

/**
 * @brief Load the icon of BenchBar, or else that of this program.
 *
 * GetIconTags() and LayoutIconA() instead of GetDiskObject(), which only gives the
 * classic picture.
 */
static void load_icon(void)
{
    static const char *const files[] = {
        "PROGDIR:BenchBar", "SYS:WBStartup/BenchBar", "PROGDIR:BenchBarPrefs"
    };
    struct Rectangle r;
    int i;

    if (!IconBase) return;
    for (i = 0; i < 3 && !icon; i++) {
        icon = GetIconTags((STRPTR)files[i], ICONGETA_FailIfUnavailable, TRUE,
                           ICONGETA_RemapIcon, FALSE, TAG_DONE);
    }
    if (!icon) return;
    LayoutIconA(icon, screen, NULL);
    if (!GetIconRectangle(NULL, icon, NULL, &r, ICONDRAWA_Frameless, TRUE, ICONDRAWA_Borderless, TRUE,
                          TAG_DONE))
        return;
    icon_width = r.MaxX - r.MinX + 1;
    icon_height = r.MaxY - r.MinY + 1;
}

/**
 * @brief Set the font of the title or of the other lines.
 * @param rp Where to draw.
 * @param title Whether it is for the title.
 */
static void set_font(struct RastPort *rp, BOOL title)
{
    SetFont(rp, title && big ? big : dri->dri_Font);
    SetSoftStyle(rp, title && !big ? FSF_BOLD : FS_NORMAL, FSF_BOLD | FSF_ITALIC | FSF_UNDERLINED);
}

/**
 * @brief Width of a text.
 * @param rp Has the font.
 * @param text The text.
 * @return The width in pixels.
 */
static WORD width_of(struct RastPort *rp, const char *text)
{
    return TextLength(rp, (STRPTR)text, strlen(text));
}

/**
 * @brief Height of the text of the head.
 * @return The height in pixels.
 */
static WORD text_height(void)
{
    return (big ? big : dri->dri_Font)->tf_YSize + TITLE_GAP + HEAD * line_height;
}

/**
 * @brief Height of the head.
 * @return The height of the icon or of the text, whichever is larger.
 */
static WORD head_height(void)
{
    WORD height = text_height();

    return height > icon_height ? height : icon_height;
}

/**
 * @brief Draw a line of text.
 * @param rp Where to draw.
 * @param x Its left edge.
 * @param y Its upper edge.
 * @param pen Its pen.
 * @param text The text.
 */
static void draw_text(struct RastPort *rp, WORD x, WORD y, LONG pen, const char *text)
{
    SetAPen(rp, pen);
    Move(rp, x, y + rp->TxBaseline);
    Text(rp, (STRPTR)text, strlen(text));
}

/**
 * @brief Draw a frame.
 * @param rp Where to draw.
 * @param x0 Left edge.
 * @param y0 Upper edge.
 * @param x1 Right edge.
 * @param y1 Lower edge.
 * @param light Pen of the left and upper line.
 * @param dark Pen of the others.
 */
static void draw_frame(struct RastPort *rp, WORD x0, WORD y0, WORD x1, WORD y1, LONG light, LONG dark)
{
    SetAPen(rp, light);
    Move(rp, x0, y1);
    Draw(rp, x0, y0);
    Draw(rp, x1, y0);
    SetAPen(rp, dark);
    Move(rp, x1, y0 + 1);
    Draw(rp, x1, y1);
    Draw(rp, x0 + 1, y1);
}

/**
 * @brief Draw the contents, the render hook of the gadget.
 * @param hook The hook.
 * @param g The gadget.
 * @param msg The message GM_RENDER.
 * @return 0.
 */
static ULONG draw(register struct Hook *hook __asm("a0"), register struct Gadget *g __asm("a2"),
                  register struct gpRender *msg __asm("a1"))
{
    struct RastPort *rp = msg->gpr_RPort;
    const UWORD *pens;
    struct TextFont *old_font;
    WORD x0 = g->LeftEdge, y0 = g->TopEdge, x1 = x0 + g->Width - 1, y1 = y0 + g->Height - 1;
    WORD x = x0 + MARGIN, y = y0 + MARGIN, tx = x + (icon_width ? icon_width + GAP : 0);
    LONG ground;
    int i;

    if (!rp || !dri || g->Width < MARGIN || g->Height < MARGIN) return 0;
    pens = dri->dri_Pens;
    old_font = rp->Font;
    ground = pen_ground >= 0 ? pen_ground : pens[BACKGROUNDPEN];
    SetDrMd(rp, JAM1);
    SetAPen(rp, ground);
    RectFill(rp, x0, y0, x1, y1);
    draw_frame(rp, x0, y0, x1, y1, pens[SHINEPEN], pens[SHADOWPEN]);
    draw_frame(rp, x0 + 2, y0 + 2, x1 - 2, y1 - 2, pens[SHADOWPEN], pens[SHINEPEN]);

    if (icon_width) {
        DrawIconState(rp, icon, NULL, x, y + (head_height() - icon_height) / 2, IDS_NORMAL,
                      ICONDRAWA_DrawInfo, (ULONG)dri, ICONDRAWA_Frameless, TRUE,
                      ICONDRAWA_Borderless, TRUE, ICONDRAWA_EraseBackground, FALSE, TAG_DONE);
        SetDrMd(rp, JAM1);
    }
    y += (head_height() - text_height()) / 2;
    set_font(rp, TRUE);
    draw_text(rp, tx, y, pen_title >= 0 && pen_title != ground ? pen_title : pens[TEXTPEN], NAME);
    y += rp->TxHeight + TITLE_GAP;
    set_font(rp, FALSE);
    for (i = 0; i < HEAD; i++, y += line_height) draw_text(rp, tx, y, pens[TEXTPEN], lines[i]);

    /* a groove between the head and the rest */
    y = y0 + MARGIN + head_height() + GAP;
    SetAPen(rp, pens[SHADOWPEN]);
    Move(rp, x, y);
    Draw(rp, x1 - MARGIN, y);
    SetAPen(rp, pens[SHINEPEN]);
    Move(rp, x, y + 1);
    Draw(rp, x1 - MARGIN, y + 1);
    y += 2 + GAP;
    for (; i < LINES; i++, y += line_height) draw_text(rp, x, y, pens[TEXTPEN], lines[i]);
    SetFont(rp, old_font);
    return 0;
}

/** The render hook. */
static struct Hook draw_hook = { { NULL, NULL }, (ULONG (*)())draw, NULL, NULL };

/** @brief Fill in the lines and measure them. */
static void measure(void)
{
    struct RastPort rp;
    WORD width, head;
    int i;

    InitRastPort(&rp);
    line_height = dri->dri_Font->tf_YSize + 2;
    set_font(&rp, TRUE);
    text_width = width_of(&rp, NAME);
    set_font(&rp, FALSE);
    min_width = 0;
    for (i = 0; i < LINES; i++) {
        width = width_of(&rp, lines[i]);
        if (i < HEAD) {
            if (width > text_width) text_width = width;
        } else if (width > min_width) {
            min_width = width;
        }
    }
    head = (icon_width ? icon_width + GAP : 0) + text_width;
    if (head > min_width) min_width = head;
    min_width += 2 * MARGIN;
}

void about_open(const char *version)
{
    pen_ground = pen_title = -1;
    if (!(GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 39))) return;
    IconBase = OpenLibrary((STRPTR)"icon.library", 44);
    DiskfontBase = OpenLibrary((STRPTR)"diskfont.library", 39);
    if (!(screen = LockPubScreen(NULL)) || !(dri = GetScreenDrawInfo(screen))) return;
    SNPrintf((STRPTR)version_text, sizeof version_text, (STRPTR)S(MSG_VERSION), (ULONG)version);
    lines[0] = S(MSG_SUBTITLE);
    lines[1] = version_text;
    lines[2] = COPYRIGHT;
    lines[3] = CONTACT;
    lines[4] = S(MSG_LICENSE);
    pen_ground = obtain(light_grey());
    pen_title = obtain(TITLE_RGB);
    big = title_font();
    load_icon();
    measure();
}

Object *about_gadget(void)
{
    return NewObject(SPACE_GetClass(), NULL,
        GA_ReadOnly, TRUE,
        SPACE_Transparent, TRUE,        /* the hook fills everything */
        SPACE_MinWidth, dri ? min_width : 0,
        SPACE_MinHeight, dri ? 2 * MARGIN + head_height() + 2 * GAP + 2 + (LINES - HEAD) * line_height : 0,
        SPACE_RenderHook, (ULONG)&draw_hook,
        TAG_DONE);
}

void about_close(void)
{
    if (icon) FreeDiskObject(icon);
    if (big) CloseFont(big);
    if (pen_ground >= 0) ReleasePen(screen->ViewPort.ColorMap, pen_ground);
    if (pen_title >= 0) ReleasePen(screen->ViewPort.ColorMap, pen_title);
    if (dri) FreeScreenDrawInfo(screen, dri);
    if (screen) UnlockPubScreen(NULL, screen);
    if (DiskfontBase) CloseLibrary(DiskfontBase);
    if (IconBase) CloseLibrary(IconBase);
    if (GfxBase) CloseLibrary((struct Library *)GfxBase);
    icon = NULL;
    big = NULL;
    dri = NULL;
    screen = NULL;
    pen_ground = pen_title = -1;
}
