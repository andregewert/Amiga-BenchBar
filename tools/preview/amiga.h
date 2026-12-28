/**
 * @file amiga.h
 * @brief The few parts of AmigaOS that src/draw.c and src/tint.c need, for the host.
 *
 * Only for tools/preview.py: it makes this file stand in for all system headers. The
 * functions are in preview.c. A bitmap has 32 bits per pixel here, so a pen is a
 * number in a table that never gets full.
 */
#ifndef AMIGA_H
#define AMIGA_H

#include <stdlib.h>

typedef unsigned char UBYTE;
typedef unsigned short UWORD;
typedef unsigned int ULONG;
typedef int LONG;
typedef short WORD;
typedef signed char BYTE;
typedef int BOOL;
typedef char *STRPTR;
typedef void *APTR;
typedef void Object;

#define TRUE 1
#define FALSE 0

struct TagItem { ULONG ti_Tag; long ti_Data; };
struct Library { int unused; };
struct BitMap { int w, h; ULONG *px; };
struct TextFont { int tf_YSize, tf_XSize, tf_Baseline; };
struct TextAttr { STRPTR ta_Name; int ta_YSize, ta_Style, ta_Flags; };
struct TextExtent { int unused; };
struct RastPort { struct BitMap *BitMap; int apen, x, y, style; const UWORD *pattern; struct TextFont *font; };
struct ColorMap { int unused; };
struct ViewPort { struct ColorMap *ColorMap; };
struct Screen { int Width, Height; struct ViewPort ViewPort; struct RastPort RastPort; };
struct DrawInfo { UWORD *dri_Pens; struct TextFont *dri_Font; };
struct Window { int LeftEdge, TopEdge, Width, Height; struct RastPort *RPort; APTR UserData; };

enum {
    DETAILPEN, BLOCKPEN, TEXTPEN, SHINEPEN, SHADOWPEN, FILLPEN, FILLTEXTPEN, BACKGROUNDPEN,
    HIGHLIGHTTEXTPEN, BARDETAILPEN, BARBLOCKPEN, BARTRIMPEN
};

#define OBP_Precision 1
#define PRECISION_GUI 1
#define PRECISION_IMAGE 0
#define PRECISION_EXACT 0
#define TAG_DONE 0
#define JAM1 0
#define FS_NORMAL 0
#define FSF_BOLD 2
#define FSF_ITALIC 4
#define BMF_MINPLANES 0
#define BMA_DEPTH 0
#define MEMF_ANY 0
#define RECTFMT_ARGB 0

extern struct Library *CyberGfxBase;

#define SetAfPt(rp, p, n) ((rp)->pattern = (p))
#define AllocVec(size, flags) malloc(size)
#define FreeVec(p) free(p)
#define WaitBlit() ((void)0)
#define OpenLibrary(name, version) NULL

void SetAPen(struct RastPort *, int);
void SetDrMd(struct RastPort *, int);
void Move(struct RastPort *, int, int);
void Draw(struct RastPort *, int, int);
void RectFill(struct RastPort *, int, int, int, int);
int ReadPixel(struct RastPort *, int, int);
void Text(struct RastPort *, const char *, int);
int TextLength(struct RastPort *, const char *, int);
int TextFit(struct RastPort *, const char *, int, struct TextExtent *, void *, int, int, int);
void SetFont(struct RastPort *, struct TextFont *);
ULONG SetSoftStyle(struct RastPort *, ULONG, ULONG);
ULONG AskSoftStyle(struct RastPort *);
void InitRastPort(struct RastPort *);
struct BitMap *AllocBitMap(int, int, int, int, struct BitMap *);
void FreeBitMap(struct BitMap *);
int GetBitMapAttr(struct BitMap *, int);
void CloseFont(struct TextFont *);
struct TextFont *OpenDiskFont(struct TextAttr *);
struct DrawInfo *GetScreenDrawInfo(struct Screen *);
void FreeScreenDrawInfo(struct Screen *, struct DrawInfo *);
LONG ObtainBestPenA(struct ColorMap *, ULONG, ULONG, ULONG, struct TagItem *);
void ReleasePen(struct ColorMap *, int);
void GetRGB32(struct ColorMap *, int, int, ULONG *);
void BltBitMapRastPort(struct BitMap *, int, int, struct RastPort *, int, int, int, int, int);
void ReadPixelArray(void *, int, int, int, struct RastPort *, int, int, int, int, int);
void WritePixelArray(void *, int, int, int, struct RastPort *, int, int, int, int, int);

#endif
