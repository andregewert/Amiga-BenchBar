/**
 * @file grab.c
 * @brief Copy the screen and save the copy as IFF ILBM.
 */
#include <exec/memory.h>
#include <exec/types.h>
#include <cybergraphx/cybergraphics.h>
#include <dos/dos.h>
#include <graphics/displayinfo.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <graphics/view.h>
#include <intuition/screens.h>
#include <workbench/workbench.h>

#include <proto/cybergraphics.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/icon.h>
#include <proto/intuition.h>
#include <proto/wb.h>

#include "grab.h"
#include "ilbm.h"

#define BUFFER 32768        /**< so many bytes are written at once */
#define COPY   0xC0         /**< minterm of the blitter: copy */

struct Library *CyberGfxBase = NULL;        /**< only open while a picture with 24 bits is saved */
struct Library *WorkbenchBase = NULL;       /**< only open while the drawer is opened */
extern struct Library *IconBase;            /**< defined in applet.c, only open while it is needed */

static struct BitMap *copy;                 /**< the copy, NULL if there is none */
static IlbmInfo info;                       /**< what is known about it */
static unsigned char palette[3 * 256];      /**< its colours, up to 8 planes */

struct BitMap *grab_bitmap(void)
{
    return copy;
}

void grab_free(void)
{
    if (!copy) return;
    WaitBlit();
    FreeBitMap(copy);
    copy = NULL;
}

/**
 * @brief The display mode for the file.
 * @param screen The screen.
 * @return The mode, 0 for a graphics card: programs would misunderstand its number.
 */
static ULONG display_mode(struct Screen *screen)
{
    struct Library *cgx = OpenLibrary((STRPTR)"cybergraphics.library", 40);
    ULONG mode = GetVPModeID(&screen->ViewPort);

    if (cgx) {
        CyberGfxBase = cgx;
        if (IsCyberModeID(mode)) mode = 0;
        CloseLibrary(cgx);
        CyberGfxBase = NULL;
    }
    return mode == (ULONG)INVALID_ID ? 0 : mode;
}

/**
 * @brief Take over the shape of the pixels.
 * @param screen The screen.
 */
static void set_aspect(struct Screen *screen)
{
    struct DrawInfo *dri = GetScreenDrawInfo(screen);
    ULONG x = 1, y = 1;

    if (dri) {
        if (dri->dri_Resolution.X && dri->dri_Resolution.Y) {
            x = dri->dri_Resolution.X;
            y = dri->dri_Resolution.Y;
        }
        FreeScreenDrawInfo(screen, dri);
    }
    while (x > 255 || y > 255) {
        x = (x + 1) / 2;
        y = (y + 1) / 2;
    }
    info.x_aspect = x;
    info.y_aspect = y;
}

LONG grab_take(struct Screen *screen)
{
    struct BitMap *from = screen->RastPort.BitMap;
    ULONG depth = GetBitMapAttr(from, BMA_DEPTH);
    int i;

    grab_free();
    if (screen->Width > ILBM_WIDTH_MAX) return ERROR_OBJECT_TOO_LARGE;
    copy = AllocBitMap(screen->Width, screen->Height, depth, 0, from);
    if (!copy) return ERROR_NO_FREE_STORE;
    BltBitMap(from, 0, 0, copy, 0, 0, screen->Width, screen->Height, COPY, 0xFF, NULL);
    WaitBlit();

    info.depth = depth > 8 ? 24 : depth;
    info.mode = depth > 8 ? 0 : display_mode(screen);
    info.palette = palette;
    set_aspect(screen);
    for (i = 0; depth <= 8 && i < 1 << depth; i++) {
        ULONG rgb[3];

        GetRGB32(screen->ViewPort.ColorMap, i, 1, rgb);
        palette[3 * i] = rgb[0] >> 24;
        palette[3 * i + 1] = rgb[1] >> 24;
        palette[3 * i + 2] = rgb[2] >> 24;
    }
    return 0;
}

/**
 * @brief Write all bytes.
 * @param file The file.
 * @param data The bytes.
 * @param length Their number.
 * @return 0 or an error of dos.library.
 */
static LONG write_all(BPTR file, const void *data, LONG length)
{
    if (Write(file, (APTR)data, length) == length) return 0;
    return IoErr() ? IoErr() : ERROR_DISK_FULL;
}

/**
 * @brief Write the lines.
 * @param file The file.
 * @param box Which part of the copy.
 * @param[out] body Their length.
 * @return 0 or an error of dos.library.
 */
static LONG write_rows(BPTR file, const ShotBox *box, LONG *body)
{
    BOOL deep = info.depth == 24;
    LONG room = BUFFER + ILBM_ROW_MAX(info.width, info.depth) + 1, used = 0, error = 0, y;
    /* ReadPixelLine8() rounds the width up */
    UBYTE *row = AllocVec(deep ? 3 * info.width : (info.width + 15) & ~15, MEMF_ANY);
    UBYTE *out = AllocVec(room, MEMF_ANY);
    struct BitMap *line = deep ? NULL : AllocBitMap((info.width + 15) & ~15, 1, info.depth, 0, NULL);
    struct RastPort from, temp;

    *body = 0;
    InitRastPort(&from);
    from.BitMap = copy;
    InitRastPort(&temp);
    temp.BitMap = line;
    if (!row || !out || (!deep && !line)) error = ERROR_NO_FREE_STORE;
    for (y = 0; !error && y < box->height; y++) {
        LONG n;

        if (deep) ReadPixelArray(row, 0, 0, 3 * info.width, &from, box->left, box->top + y, info.width, 1, RECTFMT_RGB);
        else ReadPixelLine8(&from, box->left, box->top + y, info.width, row, &temp);
        n = ilbm_row(&info, row, out + used);
        used += n;
        *body += n;
        if (used >= BUFFER) {
            error = write_all(file, out, used);
            used = 0;
        }
    }
    if (!error) {
        if (*body & 1) out[used++] = 0;
        error = write_all(file, out, used);
    }
    if (line) {
        WaitBlit();
        FreeBitMap(line);
    }
    FreeVec(out);
    FreeVec(row);
    return error;
}

/**
 * @brief Write the picture.
 * @param file The file, empty.
 * @param box Which part of the copy.
 * @return 0 or an error of dos.library.
 */
static LONG write_picture(BPTR file, const ShotBox *box)
{
    static UBYTE header[ILBM_HEADER_MAX];
    LONG body, error;

    info.width = box->width;
    info.height = box->height;
    if ((error = write_all(file, header, ilbm_header(&info, 0, header)))) return error;
    if ((error = write_rows(file, box, &body))) return error;
    if (Seek(file, 0, OFFSET_BEGINNING) == -1) return IoErr();
    return write_all(file, header, ilbm_header(&info, body, header));
}

/**
 * @brief Lock the drawer, create it if necessary.
 * @param path Its path.
 * @return The lock, 0 on failure (see IoErr()).
 */
static BPTR open_drawer(const char *path)
{
    BPTR lock = Lock((STRPTR)path, ACCESS_READ);
    struct DiskObject *icon;

    if (lock || IoErr() != ERROR_OBJECT_NOT_FOUND) return lock;
    if (!(lock = CreateDir((STRPTR)path))) return 0;
    UnLock(lock);
    if ((IconBase = OpenLibrary((STRPTR)"icon.library", 36))) {
        /* without the icon it works, too */
        if ((icon = GetDefDiskObject(WBDRAWER))) {
            icon->do_CurrentX = icon->do_CurrentY = NO_ICON_POSITION;
            PutDiskObject((STRPTR)path, icon);
            FreeDiskObject(icon);
        }
        CloseLibrary(IconBase);
        IconBase = NULL;
    }
    return Lock((STRPTR)path, ACCESS_READ);
}

/**
 * @brief Find the highest number of the files in a drawer.
 * @param drawer The drawer.
 * @param[out] number The number, 0 if there are none.
 * @return 0 or an error of dos.library.
 */
static LONG last_number(BPTR drawer, LONG *number)
{
    struct FileInfoBlock *fib = AllocDosObject(DOS_FIB, NULL);
    LONG error = 0;

    *number = 0;
    if (!fib) return ERROR_NO_FREE_STORE;
    if (!Examine(drawer, fib)) error = IoErr();
    else if (fib->fib_DirEntryType < 0) error = ERROR_OBJECT_WRONG_TYPE;
    else {
        while (ExNext(drawer, fib)) {
            LONG n = shot_number((const char *)fib->fib_FileName);

            if (n > *number) *number = n;
        }
        if (IoErr() != ERROR_NO_MORE_ENTRIES) error = IoErr();
    }
    FreeDosObject(DOS_FIB, fib);
    return error;
}

LONG grab_save(const ShotBox *box, const char *drawer, char *name)
{
    LONG error, number;
    BPTR lock, old, file;

    if (!copy) return ERROR_NO_FREE_STORE;
    if (info.depth == 24 && !(CyberGfxBase = OpenLibrary((STRPTR)"cybergraphics.library", 40)))
        return ERROR_INVALID_RESIDENT_LIBRARY;
    if (!(lock = open_drawer(drawer))) {
        error = IoErr();
    } else {
        if (!(error = last_number(lock, &number))) {
            shot_name(number + 1, name);
            old = CurrentDir(lock);
            if (!(file = Open((STRPTR)name, MODE_NEWFILE))) {
                error = IoErr();
            } else {
                error = write_picture(file, box);
                if (!Close(file) && !error) error = IoErr() ? IoErr() : ERROR_DISK_FULL;
                if (error) DeleteFile((STRPTR)name);
            }
            CurrentDir(old);
        }
        UnLock(lock);
    }
    if (CyberGfxBase) CloseLibrary(CyberGfxBase);
    CyberGfxBase = NULL;
    return error;
}

LONG grab_show_drawer(const char *drawer)
{
    struct TagItem tags[] = { { WBOPENA_Show, DDFLAGS_SHOWALL }, { TAG_DONE, 0 } };
    char path[256];
    LONG error = 0;
    BPTR lock;

    if (!(lock = open_drawer(drawer))) return IoErr();
    /* the Workbench gets the full path */
    if (!NameFromLock(lock, (STRPTR)path, sizeof path)) error = IoErr();
    UnLock(lock);
    if (error) return error;
    if (!(WorkbenchBase = OpenLibrary((STRPTR)"workbench.library", 45))) return ERROR_INVALID_RESIDENT_LIBRARY;
    SetIoErr(0);
    if (!OpenWorkbenchObjectA((STRPTR)path, tags)) error = IoErr() ? IoErr() : ERROR_OBJECT_NOT_FOUND;
    CloseLibrary(WorkbenchBase);
    WorkbenchBase = NULL;
    return error;
}
