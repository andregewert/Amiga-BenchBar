/**
 * @file preview.c
 * @brief Pictures of the themes, drawn on the host by the real src/draw.c.
 *
 * Run by tools/preview.py, which also makes font.h and the files this program reads:
 * apps.txt (one application per line: name, categories, place in the quick launch),
 * <number>.raw (their icons) and <pattern>.raw (pictures of the themes). A .raw file has
 * width, height and the pixels as 32 bit numbers.
 *
 * Usage: preview <data> <theme file> <picture.ppm> <width> <height> <hint>
 */
#include <stdio.h>
#include <string.h>

#include "amiga.h"
#include "campic.h"
#include "clippic.h"
#include "deskfile.h"
#include "draw.h"
#include "faces.h"
#include "font.h"
#include "icons.h"
#include "locale.h"
#include "meter.h"
#include "motifs.h"
#include "natsort.h"
#include "netpics.h"
#include "settings.h"
#include "startmenu.h"
#include "tint.h"

#define PENS 4096       /**< room for pens */
#define APPS 64         /**< most applications */
#define TITLE_BAR 15    /**< height of the title bar of the screen */

struct Library *CyberGfxBase;

static struct Library cgx;
static ULONG pen_rgb[PENS] = { 0xAAAAAA, 0x000000, 0xFFFFFF, 0x6688BB };   /**< the Workbench colours first */
static int pens = 4;
static int outside;     /**< pixels drawn outside of a bitmap: a mistake in draw.c */
static const char *data;    /**< directory with the files */

static struct Screen scr;
static AppEntry entry[APPS];
static const AppEntry *entries[APPS];
static AppList apps = { APPDB_VERSION, 0, entries };
static Argb *icon[APPS];    /**< width, height, pixels */

/* ---- graphics.library ---- */

static void plot(struct RastPort *rp, int x, int y, ULONG rgb)
{
    struct BitMap *b = rp->BitMap;

    if (x < 0 || y < 0 || x >= b->w || y >= b->h) outside++;
    else b->px[y * b->w + x] = rgb & 0xFFFFFF;
}

void SetAPen(struct RastPort *rp, int pen)
{
    if (pen < 0 || pen >= pens) abort();
    rp->apen = pen;
}

void SetDrMd(struct RastPort *rp, int mode) { (void)rp; (void)mode; }
void Move(struct RastPort *rp, int x, int y) { rp->x = x; rp->y = y; }

void Draw(struct RastPort *rp, int x, int y)
{
    int dx = (x > rp->x) - (x < rp->x), dy = (y > rp->y) - (y < rp->y);

    if (dx && dy) abort();      /* only straight lines are needed */
    for (;;) {
        plot(rp, rp->x, rp->y, pen_rgb[rp->apen]);
        if (rp->x == x && rp->y == y) break;
        rp->x += dx;
        rp->y += dy;
    }
}

void RectFill(struct RastPort *rp, int x0, int y0, int x1, int y1)
{
    int x, y;

    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++)
            if (!rp->pattern || (rp->pattern[y & 1] >> (15 - (x & 15)) & 1)) plot(rp, x, y, pen_rgb[rp->apen]);
}

int ReadPixel(struct RastPort *rp, int x, int y)
{
    ULONG rgb = rp->BitMap->px[y * rp->BitMap->w + x];
    int i = 0;

    while (i < pens && pen_rgb[i] != rgb) i++;
    return i < pens ? i : 0;
}

static const Glyph *glyph_of(char ch)
{
    int c = (unsigned char)ch;

    return &glyph[c >= FONT_LO && c <= FONT_HI ? c - FONT_LO : FONT_HI - FONT_LO + 1];
}

void Text(struct RastPort *rp, const char *text, int len)
{
    for (; len > 0; len--) {
        const Glyph *g = glyph_of(*text++);
        int x, y, px;
        for (y = 0; y < FONT_H; y++) {
            for (x = 0; x < g->width; x++) {
                if (!(g->bits[y] >> (31 - x) & 1)) continue;
                px = rp->x + g->kern + x + (rp->style & FSF_ITALIC ? (FONT_BASE - y) / 2 : 0);
                plot(rp, px, rp->y - FONT_BASE + y, pen_rgb[rp->apen]);
                if (rp->style & FSF_BOLD) plot(rp, px + 1, rp->y - FONT_BASE + y, pen_rgb[rp->apen]);
            }
        }
        rp->x += g->kern + g->space;
    }
}

int TextLength(struct RastPort *rp, const char *text, int len)
{
    int w = 0;

    (void)rp;
    for (; len > 0; len--, text++) w += glyph_of(*text)->kern + glyph_of(*text)->space;
    return w;
}

int TextFit(struct RastPort *rp, const char *text, int len, struct TextExtent *e, void *c, int dir, int w, int h)
{
    int n = 0;

    (void)e; (void)c; (void)dir; (void)h;
    while (n < len && TextLength(rp, text, n + 1) <= w) n++;
    return n;
}

void SetFont(struct RastPort *rp, struct TextFont *font) { rp->font = font; }
ULONG AskSoftStyle(struct RastPort *rp) { (void)rp; return 7; }

ULONG SetSoftStyle(struct RastPort *rp, ULONG style, ULONG mask)
{
    return rp->style = (rp->style & ~mask) | (style & mask);
}

void InitRastPort(struct RastPort *rp) { memset(rp, 0, sizeof *rp); }

struct BitMap *AllocBitMap(int w, int h, int depth, int flags, struct BitMap *friend_map)
{
    struct BitMap *b = malloc(sizeof *b);

    (void)depth; (void)flags; (void)friend_map;
    b->w = w;
    b->h = h;
    b->px = calloc(w * h, sizeof *b->px);
    return b;
}

void FreeBitMap(struct BitMap *b)
{
    if (b) free(b->px);
    free(b);
}

int GetBitMapAttr(struct BitMap *b, int attr) { (void)b; (void)attr; return 24; }
void CloseFont(struct TextFont *font) { (void)font; }
struct TextFont *OpenDiskFont(struct TextAttr *attr) { (void)attr; return NULL; }

struct DrawInfo *GetScreenDrawInfo(struct Screen *screen)
{
    static UWORD pen[] = { 0, 0, 1, 2, 1, 3, 1, 0, 2, 1, 2, 1 };
    static struct TextFont font = { FONT_H, 8, FONT_BASE };
    static struct DrawInfo dri = { pen, &font };

    (void)screen;
    return &dri;
}

void FreeScreenDrawInfo(struct Screen *screen, struct DrawInfo *dri) { (void)screen; (void)dri; }

LONG ObtainBestPenA(struct ColorMap *map, ULONG r, ULONG g, ULONG b, struct TagItem *tags)
{
    ULONG rgb = r >> 24 << 16 | g >> 24 << 8 | b >> 24;
    int i = 0;

    (void)map; (void)tags;
    while (i < pens && pen_rgb[i] != rgb) i++;
    if (i == PENS) abort();
    if (i == pens) pen_rgb[pens++] = rgb;
    return i;
}

void ReleasePen(struct ColorMap *map, int pen) { (void)map; (void)pen; }

void GetRGB32(struct ColorMap *map, int pen, int count, ULONG *out)
{
    int i;

    (void)map; (void)count;
    for (i = 0; i < 3; i++) out[i] = (pen_rgb[pen] >> (16 - 8 * i) & 255) * 0x01010101U;
}

void BltBitMapRastPort(struct BitMap *from, int sx, int sy, struct RastPort *rp, int x, int y, int w, int h, int mode)
{
    int i, j;

    (void)mode;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++) plot(rp, x + i, y + j, from->px[(sy + j) * from->w + sx + i]);
}

void ReadPixelArray(void *to, int dx, int dy, int pitch, struct RastPort *rp, int x, int y, int w, int h, int format)
{
    int i, j;

    (void)dx; (void)dy; (void)format;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++)
            ((Argb *)((char *)to + j * pitch))[i] = 0xFF000000U | rp->BitMap->px[(y + j) * rp->BitMap->w + x + i];
}

void WritePixelArray(void *from, int dx, int dy, int pitch, struct RastPort *rp, int x, int y, int w, int h, int format)
{
    int i, j;

    (void)dx; (void)dy; (void)format;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++) plot(rp, x + i, y + j, ((Argb *)((char *)from + j * pitch))[i]);
}

/* ---- the modules of BenchBar that need more of the system ---- */

/** Read a .raw file: width, height, pixels; NULL if there is none. */
static Argb *read_raw(const char *name)
{
    char path[1024];
    Argb head[2], *all = NULL;
    FILE *f;

    snprintf(path, sizeof path, "%s/%s.raw", data, name);
    if (!(f = fopen(path, "rb"))) return NULL;
    if (fread(head, 4, 2, f) == 2) {
        all = malloc((2 + head[0] * head[1]) * 4);
        memcpy(all, head, 8);
        if (fread(all + 2, 4, head[0] * head[1], f) != head[0] * head[1]) abort();
    }
    fclose(f);
    return all;
}

BOOL pattern_load(Pattern *p, struct Screen *screen, const char *path)
{
    const char *name = strrchr(path, '/');
    Argb *raw = read_raw(name ? name + 1 : path);

    (void)screen;
    if (!raw) return FALSE;
    p->width = raw[0];
    p->height = raw[1];
    p->own = TRUE;
    p->bitmap = AllocBitMap(raw[0], raw[1], 0, 0, NULL);
    memcpy(p->bitmap->px, raw + 2, raw[0] * raw[1] * 4);
    free(raw);
    return TRUE;
}

void pattern_free(Pattern *p)
{
    if (p->own) FreeBitMap(p->bitmap);
    memset(p, 0, sizeof *p);
}

void pattern_fill(const Pattern *p, struct RastPort *rp, int x, int y, int w, int h)
{
    int i, j;

    for (j = y; j < y + h; j++)
        for (i = x; i < x + w; i++) plot(rp, i, j, p->bitmap->px[j % p->height * p->width + i % p->width]);
}

const char *S(LONG id)
{
    return builtin[id];
}

static void draw_icon(struct RastPort *rp, int x, int y, int size, const Argb *pixels)
{
    int i;
    struct BitMap *b = rp->BitMap;

    for (i = 0; i < size * size; i++) {
        int px = x + i % size, py = y + i / size;
        if (px < 0 || py < 0 || px >= b->w || py >= b->h) { outside++; continue; }
        plot(rp, px, py, image_over(0xFF000000U | b->px[py * b->w + px], pixels[i]));
    }
}

void icons_draw(struct RastPort *rp, int x, int y, int size, int app, int back)
{
    Argb pixels[64 * 64], small[MOTIF_SIZE * MOTIF_SIZE];

    (void)back;
    if (app >= 0 && !icon[app]) app = ICON_MOTIF(MOTIF_WINDOW);
    if (app >= 0) {
        image_fit(icon[app] + 2, icon[app][0], icon[app][1], pixels, size);
    } else if (!motif_large(ICON_MOTIF(app), size, pixels)) {
        motif_pixels(ICON_MOTIF(app), small);
        image_enlarge(small, MOTIF_SIZE, pixels, size);
    }
    draw_icon(rp, x, y, size, pixels);
}

void icons_draw_pixels(struct RastPort *rp, int x, int y, int size, const Argb *pixels, int given, int back)
{
    Argb own[64 * 64];

    (void)back;
    if (given == size) memcpy(own, pixels, size * size * 4);
    else image_enlarge(pixels, given, own, size);
    draw_icon(rp, x, y, size, own);
}

/* ---- the scene ---- */

/** Read the applications and their icons. */
static void read_apps(void)
{
    char path[1024], line[256], *name, *cats, *quick;
    FILE *f;

    snprintf(path, sizeof path, "%s/apps.txt", data);
    if (!(f = fopen(path, "r"))) abort();
    while (apps.count < APPS && fgets(line, sizeof line, f)) {
        AppEntry *e = &entry[apps.count];
        name = strtok(line, "\t\n");
        cats = strtok(NULL, "\t\n");
        quick = strtok(NULL, "\t\n");
        e->name = strdup(name);
        e->category = deskfile_category_name(deskfile_category(cats));
        entries[apps.count] = e;
        e->quick = atoi(quick);
        snprintf(path, sizeof path, "%ld", (long)apps.count);
        icon[apps.count++] = read_raw(path);
    }
    fclose(f);
}

/** The number of an application. */
static int app_called(const char *name)
{
    int i;

    for (i = 0; i < (int)apps.count; i++)
        if (!strcmp(entry[i].name, name)) return i;
    return NO_ICON;
}

/** Open a window; a menu window gets what is behind it, as backdrop_create() does. */
static struct Window *open_window(const Canvas *c, int x, int y, int w, int h, int element)
{
    struct Window *win = calloc(1, sizeof *win);
    Pattern *ground;
    int percent = c->theme.look[element].opacity;

    win->LeftEdge = x;
    win->TopEdge = y;
    win->Width = w;
    win->Height = h;
    win->RPort = calloc(1, sizeof *win->RPort);
    win->RPort->BitMap = AllocBitMap(w, h, 0, 0, NULL);
    if (element == EL_BAR || percent == 100) return win;
    ground = calloc(1, sizeof *ground);
    ground->width = w;
    ground->height = h;
    ground->bitmap = AllocBitMap(w, h, 0, 0, NULL);
    tint_copy(scr.RastPort.BitMap, x, y, &(struct RastPort){ .BitMap = ground->bitmap }, 0, 0, w, h,
              pen_rgb[c->pen[element][COL_BACK]], percent);
    win->UserData = ground;
    return win;
}

/** Copy a window to the screen. */
static void show(const struct Window *win)
{
    BltBitMapRastPort(win->RPort->BitMap, 0, 0, &scr.RastPort, win->LeftEdge, win->TopEdge, win->Width,
                      win->Height, 0);
}

/** Draw the background of the Workbench with the title bar of the screen. */
static void draw_screen(void)
{
    static const char title[] = "Workbench";
    struct RastPort *rp = &scr.RastPort;
    int x, y;

    for (y = 0; y < scr.Height; y++)
        for (x = 0; x < scr.Width; x++) {
            int t = (y * 200 / scr.Height + x * 56 / scr.Width);
            plot(rp, x, y, (0x5E + t * 0x40 / 256) << 16 | (0x7E + t * 0x3A / 256) << 8 | (0x9C + t * 0x2A / 256));
        }
    SetAPen(rp, 2);
    RectFill(rp, 0, 0, scr.Width - 1, TITLE_BAR - 2);
    SetAPen(rp, 1);
    RectFill(rp, 0, TITLE_BAR - 1, scr.Width - 1, TITLE_BAR - 1);
    Move(rp, 6, FONT_BASE);
    Text(rp, title, sizeof title - 1);
}

/** Add a symbol beside the clock. */
static Symbol *add_symbol(Tray *tray, int size)
{
    Symbol *s = calloc(1, sizeof *s);

    s->has_pixels = 1;
    s->size = size;
    tray->symbol[tray->count++] = s;
    return s;
}

/** Add a window. */
static void add_window(BarState *s, const char *title, const char *app)
{
    WinEntry *e = &s->windows.entry[s->windows.count++];

    e->id = title;
    strncpy(e->title, title, sizeof e->title - 1);
    e->app = app ? app_called(app) : ICON_MOTIF(MOTIF_OTHER);
    e->picture = app ? 0 : ICON_MOTIF(MOTIF_OTHER);
}

int main(int argc, char **argv)
{
    static const MeterValues load = { 35, 1200, 2048, 38000, 65536 };
    static char text[20000];
    static Settings settings;
    static Theme theme;
    static Canvas c;
    static Layout l;
    static BarState s;
    static Tray tray;
    static const char *names[CAT_COUNT];
    int cats[CAT_COUNT], ncats, i, k, w, width, row, hover = 0, count, symbol, bar_left = 0, y;
    short sub[APPS];
    unsigned char narrow[BUTTONS_MAX];
    struct Window *win;
    FILE *f;

    if (argc != 7) return 2;
    data = argv[1];
    read_apps();
    CyberGfxBase = &cgx;
    if (!(f = fopen(argv[2], "r"))) return 1;
    text[fread(text, 1, sizeof text - 1, f)] = 0;
    fclose(f);
    theme_parse(text, &theme);
    settings_defaults(&settings);
    settings_merge(&settings, &theme.suggested);

    scr.Width = atoi(argv[4]);
    scr.Height = atoi(argv[5]);
    InitRastPort(&scr.RastPort);
    scr.RastPort.BitMap = AllocBitMap(scr.Width, scr.Height, 0, 0, NULL);
    draw_screen();
    if (!draw_init(&c, &scr, "", &theme)) return 1;

    /* the bar */
    add_window(&s, "Work:Projects", NULL);
    add_window(&s, "AmigaShell", "Shell");
    add_window(&s, "BenchBar.guide", "MultiView");
    add_window(&s, "Notes.txt", "TextEdit");
    s.windows.entry[2].hidden = 1;
    s.current = s.windows.entry[3].id;
    s.pressed = LAYOUT_START;
    s.menu = TRUE;
    s.content = settings.button_content;
    s.merged = settings.quick == QUICK_MERGED;
    s.quick_count = settings.quick ? startmenu_quick(&apps, s.quick, QUICK_MAX) : 0;
    groups_build(&s.groups, &s.windows, settings.group == GROUP_ALWAYS, s.quick, s.merged ? s.quick_count : 0,
                 ICON_MOTIF(MOTIF_WINDOW));
    groups_collect(&s.groups, &s.windows);
    for (k = 0; k < s.groups.count; k++) {
        narrow[k] = !s.groups.size[k];
        s.label[k] = narrow[k] ? "" : s.windows.entry[s.groups.first[k]].title;
    }
    symbol = theme.symbol_size;
    net_picture(NET_UP, symbol, add_symbol(&tray, symbol)->pixels);
    meter_draw(&load, &meter_colours, symbol, add_symbol(&tray, symbol)->pixels);
    clip_picture(1, symbol, add_symbol(&tray, symbol)->pixels);
    face_polar(10, 42, &face_colours, symbol, add_symbol(&tray, symbol)->pixels);
    s.tray = &tray;
    s.clock = "10:42";
    width = settings.bar_width == BAR_WIDTH_AUTO ? scr.Width
            : layout_place(scr.Width, settings.bar_width, settings.bar_position, 200, &bar_left);
    i = layout_compute(&l, width, width, c.height, theme.bar_margin, theme.bar_spacing,
                       draw_start_width(&c, s.content), draw_button_width(&c, settings.button_width, s.content),
                       draw_clock_width(&c, s.clock), symbol + TRAY_SPACE, tray.count,
                       s.merged ? 0 : s.quick_count, s.groups.count, narrow,
                       draw_button_width(&c, 0, CONTENT_ICONS));
    if (settings.bar_width == BAR_WIDTH_AUTO) {
        width = i;
        bar_left = (scr.Width - width) / 2;
        layout_compute(&l, width, scr.Width, c.height, theme.bar_margin, theme.bar_spacing,
                       draw_start_width(&c, s.content), draw_button_width(&c, settings.button_width, s.content),
                       draw_clock_width(&c, s.clock), symbol + TRAY_SPACE, tray.count, 0, s.groups.count, narrow,
                       draw_button_width(&c, 0, CONTENT_ICONS));
    }
    c.width = width;
    y = scr.Height - c.height;
    win = open_window(&c, bar_left, y, width, c.height, EL_BAR);
    draw_bar(&c, win, &l, &s);
    show(win);

    /* the start menu, one category is open */
    for (i = 0; i < CAT_COUNT; i++) names[i] = S(MSG_CAT_FIRST + i);
    ncats = startmenu_categories(&apps, cats);
    natural_order(names, cats, ncats);
    for (i = w = 0; i < ncats + 3; i++) {
        k = draw_popup_width(&c, i < ncats ? names[cats[i]] : S(MSG_MENU_RUN + i - ncats), EL_MENU, TRUE);
        if (k > w) w = k;
        if (i < ncats && cats[i] == CAT_SYSTEM) hover = i;
    }
    row = y - (ncats + 3) * c.icon_row_height - 2 * c.border;
    win = open_window(&c, bar_left, row, w, y - row, EL_MENU);
    draw_popup_frame(&c, win, EL_MENU);
    for (i = 0; i < ncats + 3; i++)
        draw_popup_row(&c, win, i, i < ncats ? names[cats[i]] : S(MSG_MENU_RUN + i - ncats),
                       i < ncats ? ICON_MOTIF(MOTIF_UTILITY + cats[i]) : ICON_MOTIF(MOTIF_RUN + i - ncats),
                       ROW_ICONS | (i < ncats ? ROW_SUBMENU : 0) | (i == ncats ? ROW_SEPARATOR : 0) |
                       (i == hover ? ROW_ACTIVE : 0));
    show(win);
    count = startmenu_apps(&apps, cats[hover], sub, APPS);
    bar_left += w;
    for (i = w = 0; i < count; i++) {
        k = draw_popup_width(&c, entry[sub[i]].name, EL_MENU, TRUE);
        if (k > w) w = k;
    }
    row = y - count * c.icon_row_height - 2 * c.border;
    win = open_window(&c, bar_left, row, w, y - row, EL_MENU);
    draw_popup_frame(&c, win, EL_MENU);
    for (i = 0; i < count; i++)
        draw_popup_row(&c, win, i, entry[sub[i]].name, sub[i],
                       ROW_ICONS | (entry[sub[i]].quick ? ROW_ACTIVE : 0));
    show(win);

    /* name of the theme as a hint */
    w = draw_tip_width(&c, argv[6]);
    win = open_window(&c, scr.Width - w - 12, TITLE_BAR + 12, w, c.row_height + 2 * c.border, EL_HINT);
    draw_popup_frame(&c, win, EL_HINT);
    draw_tip(&c, win, argv[6]);
    show(win);

    if (!(f = fopen(argv[3], "wb"))) return 1;
    fprintf(f, "P6 %d %d 255\n", scr.Width, scr.Height);
    for (i = 0; i < scr.Width * scr.Height; i++) {
        ULONG rgb = scr.RastPort.BitMap->px[i];
        fputc(rgb >> 16, f);
        fputc(rgb >> 8 & 255, f);
        fputc(rgb & 255, f);
    }
    fclose(f);
    if (outside) fprintf(stderr, "preview: %d pixels outside of a window\n", outside);
    return outside != 0;
}
