/**
 * @file pattern.c
 * @brief A picture that fills an area as a pattern.
 */
#include <exec/types.h>
#include <datatypes/datatypes.h>
#include <datatypes/datatypesclass.h>
#include <datatypes/pictureclass.h>
#include <dos/dosextens.h>
#include <graphics/gfx.h>
#include <graphics/view.h>

#include <proto/datatypes.h>
#include <proto/exec.h>
#include <proto/graphics.h>

#include <clib/alib_protos.h>

#include <string.h>

#include "pattern.h"

#define LEAST_WIDTH  128    /**< a narrower picture is repeated in the bitmap: fewer calls when drawing */
#define LEAST_HEIGHT 64     /**< the same for the height */

/**
 * @brief Repeat the picture in a bitmap of our own.
 *
 * If there is no memory for that, the bitmap of the picture stays.
 *
 * @param p The pattern with the bitmap of the picture.
 * @param screen The screen.
 */
static void enlarge(Pattern *p, struct Screen *screen)
{
    int w = p->width * ((LEAST_WIDTH + p->width - 1) / p->width);
    int h = p->height * ((LEAST_HEIGHT + p->height - 1) / p->height), x, y;
    struct BitMap *big = AllocBitMap(w, h, GetBitMapAttr(screen->RastPort.BitMap, BMA_DEPTH),
                                     BMF_MINPLANES, screen->RastPort.BitMap);

    if (!big) return;
    for (y = 0; y < h; y += p->height) {
        for (x = 0; x < w; x += p->width)
            BltBitMap(p->bitmap, 0, 0, big, x, y, p->width, p->height, 0xC0, 0xFF, NULL);
    }
    p->bitmap = big;
    p->own = TRUE;
    p->width = w;
    p->height = h;
}

BOOL pattern_load(Pattern *p, struct Screen *screen, const char *path)
{
    struct TagItem tags[] = {
        { DTA_GroupID,           GID_PICTURE },
        { PDTA_DestMode,         PMODE_V43 },
        { PDTA_UseFriendBitMap,  TRUE },
        { PDTA_Remap,            TRUE },
        { PDTA_Screen,           (ULONG)screen },
        { PDTA_FreeSourceBitMap, TRUE },
        { OBP_Precision,         PRECISION_IMAGE },
        { TAG_DONE, 0 }
    };
    struct Process *self = (struct Process *)FindTask(NULL);
    APTR old_window = self->pr_WindowPtr;
    struct BitMapHeader *header = NULL;

    memset(p, 0, sizeof *p);
    /* closed by icons_exit() */
    if (!DataTypesBase && !(DataTypesBase = OpenLibrary((STRPTR)"datatypes.library", 39)))
        return FALSE;
    /* a missing volume must not bring up a requester */
    self->pr_WindowPtr = (APTR)-1;
    p->picture = NewDTObjectA((APTR)path, tags);
    if (p->picture) {
        /* the bitmap tells whether it worked */
        DoMethod(p->picture, DTM_PROCLAYOUT, NULL, 1);
        GetDTAttrs(p->picture, PDTA_BitMapHeader, (ULONG)&header, PDTA_DestBitMap,
                   (ULONG)&p->bitmap, TAG_DONE);
        /* there is no other one if nothing had to be adapted */
        if (!p->bitmap) GetDTAttrs(p->picture, PDTA_BitMap, (ULONG)&p->bitmap, TAG_DONE);
    }
    self->pr_WindowPtr = old_window;
    if (!p->bitmap || !header || !header->bmh_Width || !header->bmh_Height) {
        p->bitmap = NULL;
        pattern_free(p);
        return FALSE;
    }
    p->width = header->bmh_Width;
    p->height = header->bmh_Height;
    if (p->width < LEAST_WIDTH || p->height < LEAST_HEIGHT) enlarge(p, screen);
    return TRUE;
}

void pattern_free(Pattern *p)
{
    /* the last fill may still be running */
    if (p->bitmap) WaitBlit();
    if (p->own) FreeBitMap(p->bitmap);
    if (p->picture) DisposeDTObject(p->picture);
    memset(p, 0, sizeof *p);
}

void pattern_fill(const Pattern *p, struct RastPort *rp, int x, int y, int w, int h)
{
    int right = x + w, bottom = y + h, left, sx, sy, dx, dy;

    for (; y < bottom; y += dy) {
        sy = y % p->height;
        dy = p->height - sy;
        if (dy > bottom - y) dy = bottom - y;
        for (left = x; left < right; left += dx) {
            sx = left % p->width;
            dx = p->width - sx;
            if (dx > right - left) dx = right - left;
            BltBitMapRastPort(p->bitmap, sx, sy, rp, left, y, dx, dy, 0xC0);
        }
    }
}
