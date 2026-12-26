/**
 * @file tint.c
 * @brief Lay a translucent colour over a picture.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <cybergraphx/cybergraphics.h>

#include <proto/cybergraphics.h>
#include <proto/exec.h>
#include <proto/graphics.h>

#include <string.h>

#include "image.h"
#include "tint.h"

#define LINES 8     /**< lines that are mixed at once */

BOOL tint_possible(struct Screen *screen)
{
    if (GetBitMapAttr(screen->RastPort.BitMap, BMA_DEPTH) <= 8) return FALSE;
    if (!CyberGfxBase) CyberGfxBase = OpenLibrary((STRPTR)"cybergraphics.library", 40);
    return CyberGfxBase != NULL;
}

BOOL tint_copy(struct BitMap *from, int sx, int sy, struct RastPort *to, int x, int y, int w, int h,
               ULONG rgb, int percent)
{
    int pitch = w * sizeof(Argb), row, n, i;
    struct RastPort rp;
    Argb *above, *below;

    if (w < 1 || h < 1) return TRUE;
    if (!(above = AllocVec(2 * LINES * pitch, MEMF_ANY))) return FALSE;
    below = above + LINES * w;
    InitRastPort(&rp);
    rp.BitMap = from;
    for (row = 0; row < h; row += n) {
        n = h - row < LINES ? h - row : LINES;
        for (i = 0; i < n * w; i++) above[i] = rgb;
        ReadPixelArray(below, 0, 0, pitch, &rp, sx, sy + row, w, n, RECTFMT_ARGB);
        image_mix(above, below, n * w, percent);
        WritePixelArray(above, 0, 0, pitch, to, x, y + row, w, n, RECTFMT_ARGB);
    }
    FreeVec(above);
    return TRUE;
}

void tint_pattern(Pattern *p, const Pattern *from, int width, int height, struct Screen *screen,
                  ULONG rgb, int percent)
{
    struct RastPort rp;

    memset(p, 0, sizeof *p);
    if (width > from->width) width = from->width;
    if (height > from->height) height = from->height;
    p->bitmap = AllocBitMap(width, height, GetBitMapAttr(screen->RastPort.BitMap, BMA_DEPTH),
                            BMF_MINPLANES, screen->RastPort.BitMap);
    if (!p->bitmap) return;
    p->own = TRUE;
    p->width = width;
    p->height = height;
    InitRastPort(&rp);
    rp.BitMap = p->bitmap;
    if (!tint_copy(from->bitmap, 0, 0, &rp, 0, 0, width, height, rgb, percent)) pattern_free(p);
}
