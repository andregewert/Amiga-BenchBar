/**
 * @file icons.c
 * @brief Small icons of the applications.
 *
 * All sources are turned into ARGB pixels and scaled by image_fit(). On
 * screens with more than 256 colours they are mixed with the background,
 * which needs cybergraphics.library. On all others each icon is remapped
 * once to pens of the screen, and pixels are either opaque or transparent.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <datatypes/datatypes.h>
#include <datatypes/pictureclass.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <graphics/gfx.h>
#include <graphics/view.h>
#include <intuition/classusr.h>
#include <workbench/icon.h>
#include <workbench/workbench.h>
#include <cybergraphx/cybergraphics.h>

#include <proto/cybergraphics.h>
#include <proto/datatypes.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/icon.h>

#include <clib/alib_protos.h>

#include <string.h>

#include "icons.h"
#include "image.h"

#define PIXELS    (ICON_SIZE * ICON_SIZE)   /**< pixels of an icon */
#define MAX_PENS  64                        /**< most pens taken from the screen */
#define NO_PEN    0xFFFF                    /**< pen_map: not looked up yet */
#define MAX_PATH  256                       /**< longest path of an icon */

struct Library *IconBase = NULL;        /**< V44 for GetIconTagList(), or NULL */
struct Library *DataTypesBase = NULL;   /**< opened for the first picture */
struct Library *CyberGfxBase = NULL;    /**< only needed on screens with many colours */

/** What is known about an icon. */
enum State {
    ICON_UNKNOWN,   /**< not needed yet */
    ICON_WANTED,    /**< to be read */
    ICON_MISSING,   /**< there is none */
    ICON_READY      /**< can be drawn */
};

/** The pixels of an icon, depending on the screen. */
typedef union Pixels {
    Argb argb[PIXELS];          /**< many colours */
    struct {
        UBYTE pen[PIXELS];      /**< the pens */
        UBYTE opaque[PIXELS];   /**< 0 where the background is visible */
    } map;                      /**< up to 256 colours */
} Pixels;

/** The icon of an application. */
typedef struct Icon {
    UBYTE state;                /**< enum State */
    Pixels *pixels;             /**< the pixels if it is ready */
} Icon;

static struct Screen *screen;   /**< the screen or NULL */
static BOOL truecolor;          /**< whether pixels are drawn as ARGB */
static const AppList *apps;     /**< the applications or NULL */
static Icon *icons;             /**< one icon per application or NULL */
static ULONG wanted;            /**< number of icons in state ICON_WANTED */
static UWORD *pen_map;          /**< pen for each colour of 4 bits per gun */
static LONG pens[MAX_PENS];     /**< pens to give back */
static int npens;               /**< their number */

/** @brief Forget all icons and give the pens back. */
static void forget(void)
{
    ULONG i;

    if (icons) {
        for (i = 0; i < apps->count; i++) {
            if (icons[i].pixels) FreeVec(icons[i].pixels);
        }
        FreeVec(icons);
        icons = NULL;
    }
    wanted = 0;
    while (npens > 0) ReleasePen(screen->ViewPort.ColorMap, pens[--npens]);
    if (pen_map) FreeVec(pen_map);
    pen_map = NULL;
}

/** @brief Get memory for the pens and, if the list is known, for the icons. */
static void prepare(void)
{
    if (!screen) return;
    /* the motifs need the pens, too */
    if (!truecolor) {
        if (!(pen_map = AllocVec(4096 * sizeof *pen_map, MEMF_ANY))) return;
        memset(pen_map, 0xFF, 4096 * sizeof *pen_map);
    }
    if (!apps || !apps->count || !IconBase) return;
    icons = AllocVec(apps->count * sizeof *icons, MEMF_CLEAR);
}

void icons_screen(struct Screen *s)
{
    forget();
    screen = s;
    if (!s) return;
    if (!IconBase) IconBase = OpenLibrary((STRPTR)"icon.library", 44);
    if (!CyberGfxBase) CyberGfxBase = OpenLibrary((STRPTR)"cybergraphics.library", 40);
    truecolor = CyberGfxBase && GetBitMapAttr(s->RastPort.BitMap, BMA_DEPTH) > 8;
    prepare();
}

void icons_apps(const AppList *list)
{
    forget();
    apps = list;
    prepare();
}

void icons_exit(void)
{
    forget();
    apps = NULL;
    screen = NULL;
    if (CyberGfxBase) CloseLibrary(CyberGfxBase);
    if (DataTypesBase) CloseLibrary(DataTypesBase);
    if (IconBase) CloseLibrary(IconBase);
    CyberGfxBase = DataTypesBase = IconBase = NULL;
}

/**
 * @brief Memory for a picture.
 * @param w Its width.
 * @param h Its height.
 * @return The memory (FreeVec()), or NULL also if the size is unusable.
 */
static Argb *alloc_picture(ULONG w, ULONG h)
{
    if (!w || !h || w > IMAGE_MAX || h > IMAGE_MAX) return NULL;
    return AllocVec(w * h * sizeof(Argb), MEMF_ANY);
}

/**
 * @brief The pixels of an icon with a palette of its own.
 * @param icon The icon.
 * @param[out] wp Width.
 * @param[out] hp Height.
 * @return The pixels (FreeVec()), or NULL if it has no such image.
 */
static Argb *read_palette_icon(struct DiskObject *icon, ULONG *wp, ULONG *hp)
{
    ULONG w = 0, h = 0, ncolors = 0, i;
    LONG mapped = FALSE, transparent = -1;
    struct ColorRegister *palette = NULL;
    UBYTE *data = NULL;
    Argb *pix;
    struct TagItem tags[] = {
        { ICONCTRLA_IsPaletteMapped,      (ULONG)&mapped },
        { ICONCTRLA_GetWidth,             (ULONG)&w },
        { ICONCTRLA_GetHeight,            (ULONG)&h },
        { ICONCTRLA_GetImageData1,        (ULONG)&data },
        { ICONCTRLA_GetPalette1,          (ULONG)&palette },
        { ICONCTRLA_GetPaletteSize1,      (ULONG)&ncolors },
        { ICONCTRLA_GetTransparentColor1, (ULONG)&transparent },
        { TAG_DONE, 0 }
    };

    IconControlA(icon, tags);
    if (!mapped || !data || !palette || !(pix = alloc_picture(w, h))) return NULL;
    for (i = 0; i < w * h; i++) {
        ULONG c = data[i];

        pix[i] = (LONG)c == transparent || c >= ncolors ? 0 :
                 255UL << 24 | (ULONG)palette[c].red << 16 | (ULONG)palette[c].green << 8 |
                 palette[c].blue;
    }
    *wp = w;
    *hp = h;
    return pix;
}

/**
 * @brief The pixels of a classic icon, in the colours of the screen.
 *
 * Colour 0 is taken as transparent. Inside the motif this makes no
 * difference as long as the background has colour 0, too.
 *
 * @param icon The icon.
 * @param[out] wp Width.
 * @param[out] hp Height.
 * @return The pixels (FreeVec()), or NULL if it has no such image.
 */
static Argb *read_classic_icon(struct DiskObject *icon, ULONG *wp, ULONG *hp)
{
    const struct Image *im = icon->do_Gadget.GadgetRender;
    Argb colors[256], *pix;
    ULONG rgb[3], words, x, y, ncolors, i;
    int p;

    if (!(icon->do_Gadget.Flags & GFLG_GADGIMAGE) || !im || !im->ImageData || im->Depth < 1 ||
        im->Depth > 8 || im->Width < 1 || im->Height < 1 ||
        !(pix = alloc_picture(im->Width, im->Height)))
        return NULL;
    ncolors = 1UL << GetBitMapAttr(screen->RastPort.BitMap, BMA_DEPTH);
    colors[0] = 0;
    for (i = 1; i < 256; i++) {
        /* the pens an icon has more than the screen would be cut off */
        GetRGB32(screen->ViewPort.ColorMap, ncolors < 256 ? i & (ncolors - 1) : i, 1, rgb);
        colors[i] = 255UL << 24 | rgb[0] >> 24 << 16 | rgb[1] >> 24 << 8 | rgb[2] >> 24;
    }
    words = (im->Width + 15) / 16;
    for (y = 0; y < (ULONG)im->Height; y++) {
        for (x = 0; x < (ULONG)im->Width; x++) {
            const UWORD *plane = im->ImageData + y * words + x / 16;
            ULONG c = 0;

            for (p = 0; p < im->Depth; p++) {
                if (im->PlanePick & (1 << p)) {
                    if (*plane & (0x8000 >> (x & 15))) c |= 1 << p;
                    plane += words * im->Height;
                } else if (im->PlaneOnOff & (1 << p)) {
                    c |= 1 << p;
                }
            }
            pix[y * im->Width + x] = colors[c];
        }
    }
    *wp = im->Width;
    *hp = im->Height;
    return pix;
}

/**
 * @brief Read an icon.
 *
 * Both kinds of images are read without remapping. An icon with palette has
 * no classic image then, so the classic one is asked for separately.
 *
 * @param name Path without ".info".
 * @param[out] wp Width.
 * @param[out] hp Height.
 * @return The pixels (FreeVec()) or NULL.
 */
static Argb *read_info(const char *name, ULONG *wp, ULONG *hp)
{
    Argb *pix = NULL;
    int classic;

    for (classic = 0; classic < 2 && !pix; classic++) {
        struct TagItem tags[] = {
            { ICONGETA_FailIfUnavailable,    TRUE },
            { ICONGETA_GetPaletteMappedIcon, !classic },
            { ICONGETA_RemapIcon,            FALSE },
            { ICONGETA_GenerateImageMasks,   FALSE },
            { TAG_DONE, 0 }
        };
        struct DiskObject *icon = GetIconTagList((STRPTR)name, tags);

        if (!icon) return NULL;
        pix = classic ? read_classic_icon(icon, wp, hp) : read_palette_icon(icon, wp, hp);
        FreeDiskObject(icon);
    }
    return pix;
}

/**
 * @brief Read a picture with datatypes.library.
 * @param path Its path.
 * @param[out] wp Width.
 * @param[out] hp Height.
 * @return The pixels (FreeVec()), or NULL if it is no picture.
 */
static Argb *read_picture(const char *path, ULONG *wp, ULONG *hp)
{
    struct TagItem tags[] = {
        { DTA_GroupID,   GID_PICTURE },
        { PDTA_DestMode, PMODE_V43 },
        { PDTA_Remap,    FALSE },
        { TAG_DONE, 0 }
    };
    struct BitMapHeader *bmhd = NULL;
    struct pdtBlitPixelArray pa;
    ULONG alpha = 0, n, i;
    Object *dto;
    Argb *pix = NULL;
    UBYTE *lut;

    if (!DataTypesBase && !(DataTypesBase = OpenLibrary((STRPTR)"datatypes.library", 39)))
        return NULL;
    if (!(dto = NewDTObjectA((APTR)path, tags))) return NULL;
    GetDTAttrs(dto, PDTA_BitMapHeader, (ULONG)&bmhd, TAG_DONE);
    if (bmhd && (pix = alloc_picture(bmhd->bmh_Width, bmhd->bmh_Height))) {
        *wp = bmhd->bmh_Width;
        *hp = bmhd->bmh_Height;
        n = *wp * *hp;
        pa.MethodID = PDTM_READPIXELARRAY;
        pa.pbpa_PixelData = pix;
        pa.pbpa_PixelFormat = PBPAFMT_ARGB;
        pa.pbpa_PixelArrayMod = *wp * 4;
        pa.pbpa_Left = 0;
        pa.pbpa_Top = 0;
        pa.pbpa_Width = *wp;
        pa.pbpa_Height = *hp;
        if (!DoMethodA(dto, (Msg)&pa)) {
            FreeVec(pix);
            pix = NULL;
        }
    }
    if (pix) {
        /* alpha channel (PNG), one transparent colour (GIF), or opaque */
        if (GetDTAttrs(dto, PDTA_AlphaChannel, (ULONG)&alpha, TAG_DONE) != 1) alpha = 0;
        if (!alpha) {
            for (i = 0; i < n; i++) pix[i] |= 255UL << 24;
        }
        if (bmhd->bmh_Masking == mskHasTransparentColor && (lut = AllocVec(n, MEMF_ANY))) {
            pa.pbpa_PixelData = lut;
            pa.pbpa_PixelFormat = PBPAFMT_LUT8;
            pa.pbpa_PixelArrayMod = *wp;
            if (DoMethodA(dto, (Msg)&pa)) {
                for (i = 0; i < n; i++) {
                    if (lut[i] == bmhd->bmh_Transparent) pix[i] = 0;
                }
            }
            FreeVec(lut);
        }
    }
    DisposeDTObject(dto);
    return pix;
}

/**
 * @brief Read the picture named by Icon.
 * @param path The path, with or without ".info".
 * @param[out] wp Width.
 * @param[out] hp Height.
 * @return The pixels (FreeVec()) or NULL.
 */
static Argb *read_named(const char *path, ULONG *wp, ULONG *hp)
{
    static char name[MAX_PATH];
    ULONG len = strlen(path);
    Argb *pix;

    if (len >= MAX_PATH) return NULL;
    strcpy(name, path);
    if (len > 5 && name[len - 5] == '.' && (name[len - 4] | 32) == 'i' &&
        (name[len - 3] | 32) == 'n' && (name[len - 2] | 32) == 'f' && (name[len - 1] | 32) == 'o')
        name[len - 5] = 0;
    else if ((pix = read_picture(path, wp, hp)))
        return pix;
    return read_info(name, wp, hp);
}

/**
 * @brief The pen for a colour.
 * @param c The colour.
 * @return The pen, taken from the screen or the nearest one.
 */
static UBYTE pen_for(Argb c)
{
    struct ColorMap *cm = screen->ViewPort.ColorMap;
    ULONG r = (c >> 20) & 15, g = (c >> 12) & 15, b = (c >> 4) & 15;
    UWORD *entry = &pen_map[r << 8 | g << 4 | b];
    LONG pen = -1;

    if (*entry == NO_PEN) {
        r *= 0x11111111UL;
        g *= 0x11111111UL;
        b *= 0x11111111UL;
        if (npens < MAX_PENS) {
            struct TagItem tags[] = { { OBP_Precision, PRECISION_IMAGE }, { TAG_DONE, 0 } };

            pen = ObtainBestPenA(cm, r, g, b, tags);
            if (pen >= 0) pens[npens++] = pen;
        }
        if (pen < 0) pen = FindColor(cm, r, g, b, -1);
        *entry = pen;
    }
    return *entry;
}

/**
 * @brief Prepare pixels for the screen.
 * @param pix The pixels; without many colours a pixel is opaque or not.
 * @param[out] out The result.
 */
static void convert(const Argb *pix, Pixels *out)
{
    int i;

    if (truecolor) {
        memcpy(out->argb, pix, sizeof out->argb);
        return;
    }
    for (i = 0; i < PIXELS; i++) {
        out->map.opaque[i] = pix[i] >> 31;
        out->map.pen[i] = out->map.opaque[i] ? pen_for(pix[i]) : 0;
    }
}

/**
 * @brief Read the icon of an application.
 * @param app The application.
 * @return The pixels (FreeVec()) or NULL.
 */
static Pixels *read_icon(const AppEntry *app)
{
    static Argb small[PIXELS];
    Argb *pix = NULL;
    Pixels *out;
    ULONG w, h;

    if (app->icon) pix = read_named(app->icon, &w, &h);
    if (!pix && app->program && strpbrk(app->program, ":/")) pix = read_info(app->program, &w, &h);
    if (!pix) return NULL;
    image_fit(pix, w, h, small, ICON_SIZE);
    FreeVec(pix);
    if ((out = AllocVec(sizeof *out, MEMF_ANY))) convert(small, out);
    return out;
}

BOOL icons_waiting(void)
{
    return wanted > 0;
}

int icons_load(void)
{
    struct Process *self = (struct Process *)FindTask(NULL);
    APTR old_window = self->pr_WindowPtr;
    ULONG i;

    if (!wanted) return -1;
    for (i = 0; icons[i].state != ICON_WANTED; i++) ;
    wanted--;
    /* a missing volume must not bring up a requester */
    self->pr_WindowPtr = (APTR)-1;
    icons[i].pixels = read_icon(&apps->entry[i]);
    self->pr_WindowPtr = old_window;
    icons[i].state = icons[i].pixels ? ICON_READY : ICON_MISSING;
    return i;
}

/**
 * @brief Draw pixels that are prepared for the screen.
 * @param rp Where to draw.
 * @param x Left edge.
 * @param y Upper edge.
 * @param p The pixels.
 * @param back Pen of the area behind them.
 */
static void paint(struct RastPort *rp, int x, int y, const Pixels *p, UBYTE back)
{
    static Argb buffer[PIXELS];
    UBYTE *chunky = (UBYTE *)buffer;
    int i;

    if (truecolor) {
        /* reading the background back keeps its exact colour on 15/16 bit screens */
        ReadPixelArray(buffer, 0, 0, ICON_SIZE * 4, rp, x, y, ICON_SIZE, ICON_SIZE, RECTFMT_ARGB);
        for (i = 0; i < PIXELS; i++) buffer[i] = image_over(buffer[i], p->argb[i]);
        WritePixelArray(buffer, 0, 0, ICON_SIZE * 4, rp, x, y, ICON_SIZE, ICON_SIZE, RECTFMT_ARGB);
    } else {
        for (i = 0; i < PIXELS; i++) chunky[i] = p->map.opaque[i] ? p->map.pen[i] : back;
        WriteChunkyPixels(rp, x, y, x + ICON_SIZE - 1, y + ICON_SIZE - 1, chunky, ICON_SIZE);
    }
}

void icons_draw_pixels(struct RastPort *rp, int x, int y, const Argb *pixels, UBYTE back)
{
    static Pixels converted;

    if (!screen || (!truecolor && !pen_map)) return;
    convert(pixels, &converted);
    paint(rp, x, y, &converted, back);
}

BOOL icons_read(const char *path, Argb *pixels)
{
    struct Process *self = (struct Process *)FindTask(NULL);
    APTR old_window = self->pr_WindowPtr;
    ULONG w, h;
    Argb *pix;

    if (!screen || !IconBase) return FALSE;
    /* a missing volume must not bring up a requester */
    self->pr_WindowPtr = (APTR)-1;
    pix = read_named(path, &w, &h);
    self->pr_WindowPtr = old_window;
    if (!pix) return FALSE;
    image_fit(pix, w, h, pixels, ICON_SIZE);
    FreeVec(pix);
    return TRUE;
}

void icons_draw(struct RastPort *rp, int x, int y, int app, UBYTE back)
{
    static Argb buffer[PIXELS];
    const Pixels *p = NULL;

    if (app >= 0) {
        if (!apps || (ULONG)app >= apps->count) return;
        if (icons && icons[app].state == ICON_UNKNOWN) {
            icons[app].state = ICON_WANTED;
            wanted++;
        }
        if (!icons || icons[app].state == ICON_MISSING) app = ICON_MOTIF(MOTIF_WINDOW);
        else if (!(p = icons[app].pixels)) return;
    }
    if (app < 0) {
        int motif = ICON_MOTIF(0) - app;

        if (motif < 0 || motif >= MOTIF_COUNT) return;
        motif_pixels(motif, buffer);
        icons_draw_pixels(rp, x, y, buffer, back);
        return;
    }
    paint(rp, x, y, p, back);
}
