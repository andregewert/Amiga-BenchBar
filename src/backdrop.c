/**
 * @file backdrop.c
 * @brief What is visible through the menus.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <graphics/clip.h>
#include <graphics/gfx.h>
#include <graphics/layers.h>
#include <graphics/rastport.h>
#include <graphics/regions.h>
#include <cybergraphx/cybergraphics.h>

#include <proto/cybergraphics.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/layers.h>

#include "backdrop.h"
#include "image.h"
#include "system.h"

#define KEEP_MS 500     /**< how long other programs may take to draw again */
#define KEEP_MAX_MS 10000   /**< the same if the system knows that they have not done it yet */
#define KEEP    4       /**< most closed windows that are remembered */
#define LINES   8       /**< lines that are mixed at once */

/** The area of a window. */
typedef struct Backdrop {
    Pattern ground;         /**< the mixed picture; first, because it stands for the whole */
    struct BitMap *raw;     /**< what was on the screen */
    struct Screen *screen;  /**< the screen */
    int left;               /**< left edge on the screen */
    int top;                /**< upper edge on the screen */
    int width;              /**< width */
    int height;             /**< height */
    ULONG closed;           /**< when the window was closed (ms) */
} Backdrop;

static Backdrop *kept[KEEP];    /**< closed windows, the last one at the end */
static int kept_count;          /**< their number */

/**
 * @brief Free an area.
 * @param b The area.
 */
static void discard(Backdrop *b)
{
    pattern_free(&b->ground);
    if (b->raw) {
        WaitBlit();
        FreeBitMap(b->raw);
    }
    FreeVec(b);
}

/**
 * @brief Forget the windows that were closed first.
 * @param n How many.
 */
static void forget(int n)
{
    int i;

    for (i = 0; i < n; i++) discard(kept[i]);
    kept_count -= n;
    for (i = 0; i < kept_count; i++) kept[i] = kept[i + n];
}

/**
 * @brief Copy what was behind a closed window to where it overlaps a new one.
 * @param from The closed window.
 * @param to The new one.
 */
static void restore(const Backdrop *from, const Backdrop *to)
{
    int x0 = from->left > to->left ? from->left : to->left;
    int y0 = from->top > to->top ? from->top : to->top;
    int x1 = from->left + from->width, y1 = from->top + from->height;

    if (x1 > to->left + to->width) x1 = to->left + to->width;
    if (y1 > to->top + to->height) y1 = to->top + to->height;
    if (x0 >= x1 || y0 >= y1) return;
    BltBitMap(from->raw, x0 - from->left, y0 - from->top, to->raw, x0 - to->left, y0 - to->top,
              x1 - x0, y1 - y0, 0xC0, 0xFF, NULL);
}

/**
 * @brief Mix the area of the window with what was on the screen.
 * @param c The canvas.
 * @param b The area with the contents of the screen; its ground stays empty if
 *          there is no memory.
 * @param element What the window is.
 * @param percent How opaque it is.
 */
static void mix(Canvas *c, Backdrop *b, int element, int percent)
{
    int pitch = b->width * sizeof(Argb), y, n;
    struct RastPort rp, raw;
    Argb *above, *below;

    if (!(above = AllocVec(2 * LINES * pitch, MEMF_ANY))) return;
    below = above + LINES * b->width;
    b->ground.bitmap = AllocBitMap(b->width, b->height,
                                   GetBitMapAttr(c->screen->RastPort.BitMap, BMA_DEPTH),
                                   BMF_MINPLANES, c->screen->RastPort.BitMap);
    if (b->ground.bitmap) {
        b->ground.own = TRUE;
        b->ground.width = b->width;
        b->ground.height = b->height;
        InitRastPort(&rp);
        rp.BitMap = b->ground.bitmap;
        InitRastPort(&raw);
        raw.BitMap = b->raw;
        draw_popup_ground(c, &rp, b->width, b->height, element);
        for (y = 0; y < b->height; y += n) {
            n = b->height - y < LINES ? b->height - y : LINES;
            ReadPixelArray(above, 0, 0, pitch, &rp, 0, y, b->width, n, RECTFMT_ARGB);
            ReadPixelArray(below, 0, 0, pitch, &raw, 0, y, b->width, n, RECTFMT_ARGB);
            image_mix(above, below, n * b->width, percent);
            WritePixelArray(above, 0, 0, pitch, &rp, 0, y, b->width, n, RECTFMT_ARGB);
        }
    }
    FreeVec(above);
}

Pattern *backdrop_create(Canvas *c, int left, int top, int width, int height, int element,
                         const Pattern *over)
{
    struct Screen *screen = c->screen;
    int percent = c->theme.look[element].opacity;
    Backdrop *b;
    int i;

    if (!c->mixing || (c->theme.look[EL_MENU].opacity == 100 && c->theme.look[EL_CONTEXT].opacity == 100 &&
                       c->theme.look[EL_SWITCHER].opacity == 100))
        return NULL;
    if (left < 0 || top < 0 || width < 1 || height < 1 ||
        left + width > screen->Width || top + height > screen->Height)
        return NULL;
    if (!(b = AllocVec(sizeof *b, MEMF_CLEAR))) return NULL;
    b->screen = screen;
    b->left = left;
    b->top = top;
    b->width = width;
    b->height = height;
    b->raw = AllocBitMap(width, height, GetBitMapAttr(screen->RastPort.BitMap, BMA_DEPTH),
                         BMF_MINPLANES, screen->RastPort.BitMap);
    if (!b->raw) {
        discard(b);
        return NULL;
    }
    BltBitMap(screen->RastPort.BitMap, left, top, b->raw, 0, 0, width, height, 0xC0, 0xFF, NULL);
    /* in this order: a window that was closed later was open before the others */
    backdrop_tick();
    for (i = 0; i < kept_count; i++) restore(kept[i], b);
    if (over) restore((const Backdrop *)over, b);
    if (percent < 100) mix(c, b, element, percent);
    return &b->ground;
}

void backdrop_release(Pattern *ground)
{
    Backdrop *b = (Backdrop *)ground;

    if (!b) return;
    pattern_free(&b->ground);
    if (kept_count == KEEP) forget(1);
    b->closed = system_milliseconds();
    kept[kept_count++] = b;
}

/**
 * @brief Test whether something at the place of a closed window waits to be drawn.
 *
 * Until then the screen shows only the background colour there. The Workbench
 * lets this wait for seconds while it is busy, e.g. starting a program.
 *
 * @param b The area of the window.
 * @return TRUE if a layer there has a damage list.
 */
static BOOL damaged(const Backdrop *b)
{
    struct Layer_Info *li = &b->screen->LayerInfo;
    const struct Layer *l;
    BOOL found = FALSE;

    LockLayerInfo(li);
    for (l = li->top_layer; l && !found; l = l->back) {
        found = l->DamageList && l->DamageList->RegionRectangle &&
                l->bounds.MinX < b->left + b->width && l->bounds.MaxX >= b->left &&
                l->bounds.MinY < b->top + b->height && l->bounds.MaxY >= b->top;
    }
    UnlockLayerInfo(li);
    return found;
}

/**
 * @brief Test whether the area of a closed window is not needed any more.
 * @param b The area.
 * @param now The time (ms).
 * @return TRUE if it can be forgotten.
 */
static BOOL expired(const Backdrop *b, ULONG now)
{
    ULONG age = now - b->closed;

    return age > KEEP_MAX_MS || (age > KEEP_MS && !damaged(b));
}

void backdrop_tick(void)
{
    ULONG now;
    int n;

    if (!kept_count) return;
    now = system_milliseconds();
    for (n = 0; n < kept_count && expired(kept[n], now); n++) ;
    if (n) forget(n);
}

void backdrop_exit(void)
{
    forget(kept_count);
}
