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

#define PIXELS    (ICON_MAX * ICON_MAX)     /**< pixels of the largest icon */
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

/**
 * The pixels of an icon, depending on the screen. With many colours they are
 * Argb. With up to 256 there is a byte with the pen for each pixel, and after
 * all of them a byte for each that is 0 where the background is visible.
 */
typedef void Pixels;

#define SLOTS 3     /**< number of sizes: bar, menu, #ICON_MAX */

/** The icon of an application in all sizes; of the same ones only the first is used. */
typedef struct Icon {
    UBYTE state[SLOTS];         /**< enum State */
    Pixels *pixels[SLOTS];          /**< the pixels if it is ready */
} Icon;

/** The icon of a program that is in no list; the size for the menu is only used if it is #ICON_MAX. */
typedef struct Program {
    char *file;                 /**< the program (FreeVec()), NULL: not used */
    UBYTE state[SLOTS];         /**< enum State */
    Pixels *pixels[SLOTS];      /**< the pixels if it is ready */
} Program;

static Program programs[ICON_PROGRAMS];     /**< see icons_program() */
static struct Screen *screen;   /**< the screen or NULL */
static BOOL truecolor;          /**< whether pixels are drawn as ARGB */
static const AppList *apps;     /**< the applications or NULL */
static Icon *icons;             /**< one icon per application or NULL */
static int sizes[SLOTS] = { ICON_SIZE, ICON_SIZE, ICON_MAX };   /**< width and height */
static Argb work[PIXELS];       /**< pixels before convert() */
static ULONG wanted;            /**< number of icons in state ICON_WANTED */
static UWORD *pen_map;          /**< pen for each colour of 4 bits per gun */
static LONG pens[MAX_PENS];     /**< pens to give back */
static int npens;               /**< their number */

/**
 * @brief Set the state of a program's icon, and count those to be read.
 * @param p The program; its pixels are freed.
 * @param slot Which size.
 * @param state enum State.
 */
static void set_program(Program *p, int slot, int state)
{
    if (p->state[slot] == ICON_WANTED) wanted--;
    if (state == ICON_WANTED) wanted++;
    if (p->pixels[slot]) FreeVec(p->pixels[slot]);
    p->pixels[slot] = NULL;
    p->state[slot] = state;
}

/**
 * @brief Forget the icon of a program in all sizes.
 * @param p The program; its file stays known.
 */
static void clear_program(Program *p)
{
    int slot;

    for (slot = 0; slot < SLOTS; slot++) set_program(p, slot, ICON_UNKNOWN);
}

/**
 * @brief Which size it is.
 * @param size Width and height.
 * @return The first place in #sizes.
 */
static int slot_of(int size)
{
    return size == sizes[0] ? 0 : size == sizes[1] ? 1 : 2;
}

/** @brief Forget all icons and give the pens back; the files of the programs stay known. */
static void forget(void)
{
    ULONG i;
    int slot;

    for (i = 0; i < ICON_PROGRAMS; i++) clear_program(&programs[i]);
    if (icons) {
        for (i = 0; i < apps->count; i++) {
            for (slot = 0; slot < SLOTS; slot++) {
                if (icons[i].pixels[slot]) FreeVec(icons[i].pixels[slot]);
            }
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

void icons_sizes(int bar, int menu)
{
    if (bar == sizes[0] && menu == sizes[1]) return;
    forget();
    sizes[0] = bar;
    sizes[1] = menu;
    prepare();
}

void icons_apps(const AppList *list)
{
    forget();
    apps = list;
    prepare();
}

const char *icons_program_file(int app)
{
    return app <= ICON_PROGRAM(0) && app > ICON_PROGRAM(ICON_PROGRAMS) ? programs[ICON_PROGRAM(0) - app].file : NULL;
}

int icons_program(const char *file)
{
    int i, place = -1;

    for (i = 0; i < ICON_PROGRAMS; i++) {
        if (!programs[i].file) place = i;
        else if (!strcmp(programs[i].file, file)) return ICON_PROGRAM(i);
    }
    if (place < 0 || !(programs[place].file = AllocVec(strlen(file) + 1, MEMF_ANY))) return 0;
    strcpy(programs[place].file, file);
    set_program(&programs[place], 0, ICON_WANTED);
    return ICON_PROGRAM(place);
}

void icons_programs_used(const int *used, int count)
{
    int i, k;

    for (i = 0; i < ICON_PROGRAMS; i++) {
        for (k = 0; k < count && used[k] != ICON_PROGRAM(i); k++) ;
        if (k < count || !programs[i].file) continue;
        clear_program(&programs[i]);
        FreeVec(programs[i].file);
        programs[i].file = NULL;
    }
}

void icons_exit(void)
{
    forget();
    icons_programs_used(NULL, 0);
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
 * difference as long as the background has colour 0, too. Flat ones get
 * square pixels (image_square_pixels()).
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
        !(pix = alloc_picture(im->Width, 2UL * im->Height)))     /* room for image_square_pixels() */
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
    *hp = image_square_pixels(pix, im->Width, im->Height);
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
 * @param n Their number.
 * @param[out] out The result, room for n Argb.
 */
static void convert(const Argb *pix, int n, Pixels *out)
{
    UBYTE *pen = out, *opaque = pen + n;
    int i;

    if (truecolor) {
        memcpy(out, pix, n * sizeof *pix);
        return;
    }
    for (i = 0; i < n; i++) {
        opaque[i] = pix[i] >> 31;
        pen[i] = opaque[i] ? pen_for(pix[i]) : 0;
    }
}

/**
 * @brief Bring a picture to the size of an icon and prepare it for the screen.
 * @param pix The picture, is freed.
 * @param w Its width.
 * @param h Its height.
 * @param size Wanted width and height.
 * @return The pixels (FreeVec()) or NULL.
 */
static Pixels *fit_icon(Argb *pix, ULONG w, ULONG h, int size)
{
    Pixels *out;

    image_fit(pix, w, h, work, size);
    FreeVec(pix);
    if ((out = AllocVec(size * size * sizeof(Argb), MEMF_ANY))) convert(work, size * size, out);
    return out;
}

/**
 * @brief Read the icon of an application.
 * @param app The application.
 * @param size Wanted width and height.
 * @return The pixels (FreeVec()) or NULL.
 */
static Pixels *read_icon(const AppEntry *app, int size)
{
    Argb *pix = NULL;
    ULONG w, h;

    if (app->icon) pix = read_named(app->icon, &w, &h);
    if (!pix && app->program && strpbrk(app->program, ":/")) pix = read_info(app->program, &w, &h);
    return pix ? fit_icon(pix, w, h, size) : NULL;
}

BOOL icons_waiting(void)
{
    return wanted > 0;
}

int icons_load(void)
{
    struct Process *self = (struct Process *)FindTask(NULL);
    APTR old_window = self->pr_WindowPtr;
    ULONG count = icons ? apps->count : 0, i, w, h;
    int slot = 0, result = -1;

    if (!wanted) return -1;
    /* a missing volume must not bring up a requester */
    self->pr_WindowPtr = (APTR)-1;
    for (i = 0; i < count; i++) {
        for (slot = 0; slot < SLOTS && icons[i].state[slot] != ICON_WANTED; slot++) ;
        if (slot < SLOTS) break;
    }
    if (i < count) {
        wanted--;
        icons[i].pixels[slot] = read_icon(apps->entry[i], sizes[slot]);
        icons[i].state[slot] = icons[i].pixels[slot] ? ICON_READY : ICON_MISSING;
        result = i;
    } else {
        for (i = 0; i < ICON_PROGRAMS; i++) {
            for (slot = 0; slot < SLOTS && programs[i].state[slot] != ICON_WANTED; slot++) ;
            if (slot < SLOTS) break;
        }
        if (i < ICON_PROGRAMS) {
            Argb *pix = IconBase ? read_info(programs[i].file, &w, &h) : NULL;

            set_program(&programs[i], slot, ICON_MISSING);
            if (pix && (programs[i].pixels[slot] = fit_icon(pix, w, h, sizes[slot])))
                programs[i].state[slot] = ICON_READY;
            result = ICON_PROGRAM(i);
        }
    }
    self->pr_WindowPtr = old_window;
    return result;
}

/**
 * @brief Draw pixels that are prepared for the screen.
 * @param rp Where to draw.
 * @param x Left edge.
 * @param y Upper edge.
 * @param size Width and height.
 * @param p The pixels.
 * @param back Pen of the area behind them or #ICONS_OVER.
 */
static void paint(struct RastPort *rp, int x, int y, int size, const Pixels *p, int back)
{
    static Argb buffer[PIXELS];
    const Argb *argb = p;
    const UBYTE *pen = p;
    UBYTE *chunky = (UBYTE *)buffer;
    int n = size * size, end, i;

    if (truecolor) {
        /* reading the background back keeps its exact colour on 15/16 bit screens */
        ReadPixelArray(buffer, 0, 0, size * 4, rp, x, y, size, size, RECTFMT_ARGB);
        for (i = 0; i < n; i++) buffer[i] = image_over(buffer[i], argb[i]);
        WritePixelArray(buffer, 0, 0, size * 4, rp, x, y, size, size, RECTFMT_ARGB);
    } else if (back == ICONS_OVER) {
        /* piece by piece: there is no call that leaves out pixels on all graphics cards */
        for (i = 0; i < n; i = end) {
            int line = i / size;

            for (end = i; end < (line + 1) * size && pen[n + end] == pen[n + i]; end++)
                chunky[end - i] = pen[end];
            if (pen[n + i])
                WriteChunkyPixels(rp, x + i % size, y + line, x + (end - 1) % size, y + line, chunky, size);
        }
    } else {
        for (i = 0; i < n; i++) chunky[i] = pen[n + i] ? pen[i] : back;
        WriteChunkyPixels(rp, x, y, x + size - 1, y + size - 1, chunky, size);
    }
}

/**
 * @brief Convert pixels and draw them.
 * @param rp Where to draw.
 * @param x Left edge.
 * @param y Upper edge.
 * @param size Width and height.
 * @param pixels The pixels.
 * @param back Pen of the area behind them or #ICONS_OVER.
 */
static void draw_pixels(struct RastPort *rp, int x, int y, int size, const Argb *pixels, int back)
{
    static Argb converted[PIXELS];

    if (!screen || (!truecolor && !pen_map)) return;
    convert(pixels, size * size, converted);
    paint(rp, x, y, size, converted, back);
}

void icons_draw_pixels(struct RastPort *rp, int x, int y, int size, const Argb *pixels, int given, int back)
{
    if (given != size) {
        if (given < size) image_enlarge(pixels, given, work, size);
        else image_fit(pixels, given, given, work, size);
        pixels = work;
    }
    draw_pixels(rp, x, y, size, pixels, back);
}

BOOL icons_read(const char *path, Argb *pixels, int size)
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
    image_fit(pix, w, h, pixels, size);
    FreeVec(pix);
    return TRUE;
}

void icons_draw(struct RastPort *rp, int x, int y, int size, int app, int back)
{
    const Pixels *p = NULL;
    int slot = slot_of(size);

    if (app >= 0) {
        if (!apps || (ULONG)app >= apps->count) return;
        if (icons && icons[app].state[slot] == ICON_UNKNOWN) {
            icons[app].state[slot] = ICON_WANTED;
            wanted++;
        }
        if (!icons || icons[app].state[slot] == ICON_MISSING) app = ICON_MOTIF(MOTIF_WINDOW);
        else if (!(p = icons[app].pixels[slot])) return;
    }
    if (app <= ICON_PROGRAM(0) && app > ICON_PROGRAM(ICON_PROGRAMS)) {
        Program *program = &programs[ICON_PROGRAM(0) - app];

        if (program->file && program->state[slot] == ICON_UNKNOWN) set_program(program, slot, ICON_WANTED);
        p = program->pixels[slot];
        if (!p) app = ICON_MOTIF(MOTIF_WINDOW);
    }
    if (!p) {
        Argb small[MOTIF_SIZE * MOTIF_SIZE];
        int motif = ICON_MOTIF(0) - app;

        if (motif < 0 || motif >= MOTIF_COUNT) return;
        if (!motif_large(motif, size, work)) {
            motif_pixels(motif, small);
            image_enlarge(small, MOTIF_SIZE, work, size);
        }
        draw_pixels(rp, x, y, size, work, back);
        return;
    }
    paint(rp, x, y, size, p, back);
}
