/**
 * @file hosttest.c
 * @brief Host test of the portable modules (window list, layout, start menu, icons,
 *        settings).
 */
#include <stdio.h>
#include <string.h>

#include "applets.h"
#include "appmatch.h"
#include "calendar.h"
#include "image.h"
#include "layout.h"
#include "motifs.h"
#include "recent.h"
#include "settings.h"
#include "timeformat.h"
#include "startmenu.h"
#include "theme.h"
#include "tray.h"
#include "badge.h"
#include "switcher.h"
#include "groups.h"
#include "winlist.h"
#include "../prefs/tooltypes.h"

static int failed;  /**< number of failed checks */

/** Check a condition and report it with its line. */
#define CHECK(c) do { if (!(c)) { printf("line %d: %s\n", __LINE__, #c); failed++; } } while (0)

static char ids[WINLIST_MAX + 8];   /**< addresses serve as window identities */

/**
 * @brief Fill a snapshot entry.
 * @param e The entry.
 * @param n Number of the window.
 * @param title Its title.
 * @param hidden Its state.
 */
static void put(WinEntry *e, int n, const char *title, int hidden)
{
    memset(e, 0, sizeof *e);
    e->id = &ids[n];
    strcpy(e->title, title);
    e->hidden = hidden;
}

/** @brief Order, titles and hidden windows of the list. */
static void test_winlist(void)
{
    static WinList l;
    static WinEntry s[WINLIST_MAX + 8];
    int i;

    put(&s[0], 1, "A", 0);
    put(&s[1], 2, "B", 0);
    put(&s[2], 3, "secret", 1);
    CHECK(winlist_update(&l, s, 3) && l.count == 2);
    CHECK(!winlist_update(&l, s, 3));

    /* another order of the snapshot does not move the buttons */
    put(&s[0], 2, "B", 0);
    put(&s[1], 4, "C", 0);
    put(&s[2], 1, "A2", 0);
    CHECK(winlist_update(&l, s, 3) && l.count == 3);
    CHECK(winlist_find(&l, &ids[1]) == 0 && !strcmp(l.entry[0].title, "A2"));
    CHECK(winlist_find(&l, &ids[4]) == 2);

    /* hidden by the bar: the request is pending, then done, then undone */
    l.entry[0].ours = 1;
    CHECK(!winlist_update(&l, s, 3) && l.entry[0].ours);
    s[2].hidden = 1;
    CHECK(winlist_update(&l, s, 3) && l.count == 3 && l.entry[0].hidden);
    s[2].hidden = 0;
    CHECK(winlist_update(&l, s, 3) && !l.entry[0].ours && !l.entry[0].hidden);

    /* hidden by its program: no button; closing removes the button */
    s[2].hidden = 1;
    CHECK(winlist_update(&l, s, 3) && l.count == 2 && winlist_find(&l, &ids[1]) < 0);
    CHECK(winlist_update(&l, s, 1) && l.count == 1 && l.entry[0].id == &ids[2]);

    for (i = 0; i < WINLIST_MAX + 8; i++) put(&s[i], i, "x", 0);
    CHECK(winlist_update(&l, s, WINLIST_MAX + 8) && l.count == WINLIST_MAX);
    CHECK(winlist_update(&l, s, 0) && l.count == 0);
}

/** Windows of the same program that share a button. */
static void test_groups(void)
{
    enum { COMMON = -101, DRAWER = -115, FILE1 = -1000 };
    static const struct { int app, owner, picture; } w[] = {
        { 3, 1, 0 },                    /* 0: a program of AppDb */
        { WIN_APP_NONE, 2, FILE1 },     /* 1: a program file */
        { WIN_APP_NONE, 3, DRAWER },    /* 2 */
        { 3, 4, FILE1 },                /* 3: AppDb comes first */
        { WIN_APP_NONE, 5, FILE1 },     /* 4: started twice */
        { WIN_APP_NONE, 3, COMMON },    /* 5: a requester of the Workbench */
        { WIN_APP_NONE, 6, COMMON },    /* 6: unknown, the same task as 8 */
        { WIN_APP_NONE, 3, DRAWER },    /* 7 */
        { WIN_APP_NONE, 6, 0 },         /* 8 */
        { WIN_APP_UNKNOWN, 0, 0 },      /* 9 and 10: belong to nobody */
        { WIN_APP_UNKNOWN, 0, 0 }
    };
    static const short of[] = { 0, 1, 2, 0, 1, 3, 4, 2, 4, 5, 6 };
    static const short order[] = { 0, 3, 1, 4, 2, 7, 5, 6, 8, 9, 10 };
    static const short quick[] = { 7, 3, 4 };
    static WinList l;
    Groups g;
    int i, n = sizeof w / sizeof *w;

    l.count = n;
    for (i = 0; i < n; i++) {
        l.entry[i].id = &ids[i];
        l.entry[i].app = w[i].app;
        l.entry[i].picture = w[i].picture;
        l.entry[i].owner = w[i].owner ? &ids[w[i].owner] : NULL;
    }
    groups_build(&g, &l, 0, NULL, 0, COMMON);
    CHECK(g.count == n);
    for (i = 0; i < n; i++) CHECK(g.of[i] == i && g.first[i] == i && g.size[i] == 1);
    CHECK(!groups_collect(&g, &l));
    for (i = 0; i < n; i++) CHECK(l.entry[i].id == &ids[i]);

    groups_build(&g, &l, 1, NULL, 0, COMMON);
    CHECK(g.count == 7 && g.size[0] == 2 && g.size[2] == 2 && g.size[3] == 1);
    for (i = 0; i < n; i++) CHECK(g.of[i] == of[i]);
    CHECK(groups_find(&g, &l, &ids[7]) == 2 && groups_find(&g, &l, &g) == -1);

    /* together, and nothing else changes */
    CHECK(groups_collect(&g, &l));
    for (i = 0; i < n; i++) CHECK(l.entry[i].id == &ids[order[i]] && g.of[i] == of[order[i]]);
    CHECK(g.first[1] == 2 && g.first[4] == 7 && g.first[6] == 10);
    CHECK(!groups_collect(&g, &l));
    for (i = 0; i < n; i++) CHECK(l.entry[i].id == &ids[order[i]]);

    /* applications for quick launch: 7 without window, 3 with two, once together, once not */
    groups_build(&g, &l, 1, quick, 3, COMMON);
    CHECK(g.fixed == 3 && g.count == 9 && g.app[0] == 7 && g.app[1] == 3 && g.app[2] == 4 && g.app[3] == -1);
    CHECK(!g.size[0] && g.size[1] == 2 && !g.size[2] && g.size[3] == 2);
    CHECK(groups_empty(&g, 7) == 0 && groups_empty(&g, 3) == -1 && groups_empty(&g, 5) == -1);
    CHECK(!groups_collect(&g, &l) && groups_find(&g, &l, &ids[3]) == 1);
    /* the windows of 3 come first, wherever they were */
    l.entry[0].app = WIN_APP_NONE;
    l.entry[5].app = l.entry[10].app = 3;
    groups_build(&g, &l, 0, quick, 3, COMMON);
    CHECK(g.fixed == 5 && g.count == n + 2 && g.app[3] == 3 && g.app[4] == 4 && g.app[5] == -1);
    CHECK(groups_collect(&g, &l) && l.entry[0].app == 3 && l.entry[1].app == 3 && l.entry[2].app == 3);
    CHECK(g.first[1] == 0 && g.first[3] == 2 && g.size[3] == 1 && !g.size[4] && g.first[5] == 3);
    CHECK(!groups_collect(&g, &l));

    l.count = 0;
    groups_build(&g, &l, 1, NULL, 0, COMMON);
    CHECK(g.count == 0);
    groups_build(&g, &l, 1, quick, 3, COMMON);
    CHECK(g.count == 3 && !groups_collect(&g, &l) && !g.size[2]);
}

/** @brief Going through the visible windows in both directions. */
static void test_next(void)
{
    static WinList l;
    static int ids[4];
    WinEntry s[4];
    int i;

    memset(&l, 0, sizeof l);
    memset(s, 0, sizeof s);
    CHECK(winlist_next(&l, NULL, 1) == -1 && winlist_next(&l, NULL, -1) == -1);
    for (i = 0; i < 4; i++) s[i].id = &ids[i];
    winlist_update(&l, s, 4);
    for (i = 0; i < 4; i++) l.entry[i].ours = 1;    /* else hidden ones are removed */
    s[1].hidden = 1;
    winlist_update(&l, s, 4);
    CHECK(winlist_next(&l, &ids[0], 1) == 2 && winlist_next(&l, &ids[2], -1) == 0);
    CHECK(winlist_next(&l, &ids[3], 1) == 0 && winlist_next(&l, &ids[0], -1) == 3);
    CHECK(winlist_next(&l, &ids[1], 1) == 2 && winlist_next(&l, &ids[1], -1) == 0);
    CHECK(winlist_next(&l, NULL, 1) == 0 && winlist_next(&l, NULL, -1) == 3);
    for (i = 0; i < 3; i++) s[i].hidden = 1;
    winlist_update(&l, s, 4);
    CHECK(winlist_next(&l, &ids[3], 1) == 3 && winlist_next(&l, NULL, -1) == 3);
    s[3].hidden = 1;
    winlist_update(&l, s, 4);
    CHECK(winlist_next(&l, &ids[3], 1) == -1);
}

/** @brief Windows that are hidden together come back in the old order. */
static void test_together(void)
{
    static WinList l;
    static int ids[4];
    WinEntry s[4];
    int i;

    memset(&l, 0, sizeof l);
    memset(s, 0, sizeof s);
    for (i = 0; i < 4; i++) s[i].id = &ids[i];
    s[0].together = 7;      /* a snapshot does not count */
    s[0].urgent = 1;
    winlist_update(&l, s, 4);
    CHECK(winlist_together(&l) < 0 && !l.entry[0].together && !l.entry[0].urgent);
    /* what the bar has noted stays with the window, also if its button moves */
    l.entry[2].urgent = 1;
    winlist_update(&l, s + 1, 3);
    CHECK(l.count == 3 && l.entry[1].urgent && !l.entry[2].urgent);
    winlist_update(&l, s, 0);
    winlist_update(&l, s, 4);

    /* the last one was hidden alone */
    for (i = 0; i < 4; i++) {
        static const int depth[] = { 5, 2, 9, 0 };

        l.entry[i].ours = 1;
        l.entry[i].together = depth[i];
    }
    CHECK(winlist_together(&l) < 0);    /* not hidden yet */
    for (i = 0; i < 4; i++) s[i].hidden = 1;
    winlist_update(&l, s, 4);
    CHECK(winlist_together(&l) == 1);
    l.entry[1].together = 0;
    CHECK(winlist_together(&l) == 0);

    /* shown by its button: does not belong to the others any more */
    s[0].hidden = 0;
    winlist_update(&l, s, 4);
    CHECK(!l.entry[0].together && winlist_together(&l) == 2);
    l.entry[2].together = 0;
    CHECK(winlist_together(&l) < 0);
}

/** @brief Buttons stay on the bar and do not overlap, whatever the size. */
static void test_layout(void)
{
    static Layout l, m;
    int width, n, i, clock, quick, tray, tray_width, needed, now;

    for (width = 60; width <= 1920; width += 31) {
        for (n = 0; n <= 2 * WINLIST_MAX + 1; n++) {
            clock = n & 1 ? 70 : 0;
            quick = n % 20;
            tray = n * 7 % 19;
            tray_width = 20 + n % 3 * 8;
            needed = layout_compute(&l, width, width, 20, n % 5, n % 3 * 2, 50, 160, clock, tray_width, tray, quick, n / 2, NULL, 0);
            /* the caller groups the windows if this says that they do not fit */
            CHECK(l.squeezed ? l.count < n / 2 || l.button[0].w < 160 : l.count == n / 2);
            CHECK(l.tray_count <= tray && l.tray_count <= TRAY_MAX);
            CHECK(l.tray_count >= (tray < 4 ? tray : 4) || width < 640);
            CHECK(!l.area.w == !(l.clock.w || l.tray_count));
            CHECK(l.area.x + l.area.w == l.clock.x + l.clock.w);
            if (l.tray_count) CHECK(l.area.x < l.tray[0].x);
            for (i = 0; i < l.tray_count; i++) {
                const Box *b = &l.tray[i];
                CHECK(b->x + b->w <= l.clock.x && b->x + b->w <= l.area.x + l.area.w);
                CHECK(!i || b->x == b[-1].x + b[-1].w);
                CHECK(layout_hit(&l, b->x, b->y) == LAYOUT_TRAY - i);
                CHECK(LAYOUT_IS_TRAY(LAYOUT_TRAY - i));
            }
            CHECK(l.quick_count <= quick && l.quick_count <= QUICK_MAX);
            CHECK(l.quick_count >= (quick < 8 ? quick : 8) || width < 640);
            for (i = 0; i < l.quick_count; i++) {
                const Box *b = &l.quick[i];
                CHECK(b->x >= (i ? b[-1].x + b[-1].w : l.start.x + l.start.w));
                CHECK(b->x + b->w <= l.area.x && b->y + b->h <= 20);
                CHECK(l.count == 0 || b->x + b->w <= l.button[0].x);
                CHECK(layout_hit(&l, b->x, b->y) == LAYOUT_QUICK - i);
            }
            CHECK(l.clock.w == 0 || (l.clock.w == clock && l.clock.x + l.clock.w <= width));
            CHECK(l.clock.w == clock || width < 200);
            CHECK(layout_hit(&l, l.clock.x, l.clock.y) == (l.clock.w ? LAYOUT_CLOCK : LAYOUT_NONE));
            if (l.count > 0) CHECK(l.button[l.count - 1].x + l.button[l.count - 1].w <= l.area.x);
            CHECK(l.count <= n / 2);
            for (i = 0; i < l.count; i++) {
                const Box *b = &l.button[i];
                CHECK(b->w >= b->h && b->w <= 160 && b->x + b->w <= width);
                CHECK(b->y + b->h <= 20);
                CHECK(b->x >= (i ? b[-1].x + b[-1].w : l.start.x + l.start.w));
                CHECK(layout_hit(&l, b->x, b->y) == i);
                CHECK(layout_hit(&l, b->x + b->w, b->y) != i);
            }
            /* a bar of the needed width has the same buttons; a narrower one stays in order */
            CHECK(needed <= width);
            CHECK(layout_compute(&m, needed, width, 20, n % 5, n % 3 * 2, 50, 160, clock, tray_width, tray, quick, n / 2, NULL, 0) == needed);
            CHECK(m.count == l.count && m.quick_count == l.quick_count && m.tray_count == l.tray_count);
            CHECK(m.clock.w == l.clock.w && (!l.count || m.button[0].w == l.button[0].w));
            now = 60 + (n * 37 + width) % 400;
            if (now < needed && now >= 200) {
                layout_compute(&m, now, width, 20, n % 5, n % 3 * 2, 50, 160, clock, tray_width, tray, quick, n / 2, NULL, 0);
                i = m.start.x + m.start.w;
                if (m.quick_count) i = m.quick[m.quick_count - 1].x + m.quick[m.quick_count - 1].w;
                if (m.count) i = m.button[m.count - 1].x + m.button[m.count - 1].w;
                CHECK(i <= m.area.x && m.area.x + m.area.w <= now);
            }
        }
    }
    /* buttons that only show an icon */
    for (width = 200; width <= 1920; width += 17) {
        for (n = 0; n <= BUTTONS_MAX; n++) {
            unsigned char narrow[BUTTONS_MAX];

            for (i = 0; i < n; i++) narrow[i] = (i * 5 + width) % 3 == 0;
            needed = layout_compute(&l, width, width, 20, 2, n % 3, 50, 160, 0, 20, 0, 0, n, narrow, 24);
            CHECK(needed <= width && l.count <= n && (l.squeezed || l.count == n));
            for (i = 0; i < l.count; i++) {
                const Box *b = &l.button[i];

                CHECK(b->w >= b->h && b->w <= (narrow[i] ? 24 : 160) && b->x + b->w <= width - 2);
                CHECK(!i || b->x == b[-1].x + b[-1].w + n % 3);
                CHECK(l.squeezed || b->w == (narrow[i] ? 24 : 160));
                CHECK(layout_hit(&l, b->x, b->y) == i);
            }
            CHECK(layout_compute(&m, needed, width, 20, 2, n % 3, 50, 160, 0, 20, 0, 0, n, narrow, 24) == needed);
            CHECK(m.count == l.count);
        }
    }
    CHECK(layout_place(640, 100, 2, 200, &i) == 640 && i == 0);
    CHECK(layout_place(640, 50, 0, 200, &i) == 320 && i == 0);
    CHECK(layout_place(640, 50, 1, 200, &i) == 320 && i == 160);
    CHECK(layout_place(640, 50, 2, 200, &i) == 320 && i == 320);
    CHECK(layout_place(640, 20, 2, 200, &i) == 200 && i == 440);
    CHECK(layout_place(640, 20, 1, 900, &i) == 640 && i == 0);
    layout_compute(&l, 640, 640, 20, 2, 2, 50, 160, 0, 20, 0, 0, 2, NULL, 0);
    CHECK(l.count == 2 && l.button[0].w == 160);
    CHECK(layout_hit(&l, 10, 10) == LAYOUT_START);
    CHECK(layout_hit(&l, 639, 10) == LAYOUT_NONE);
    CHECK(!LAYOUT_IS_TRAY(LAYOUT_QUICK) && !LAYOUT_IS_TRAY(LAYOUT_CLOCK) && !LAYOUT_IS_TRAY(0));
}

/** Test order, limits and events of the symbols beside the clock. */
static void test_tray(void)
{
    static Symbol s[TRAY_MAX + 2];
    static Tray t;
    SymbolEvent e = { 1, 0, { 0, 0, 0, 0 } };
    int i;

    for (i = 0; i < TRAY_MAX + 2; i++) {
        sprintf(s[i].name, "Test %d", 20 - i);
        s[i].number = 100 + i;
    }
    for (i = 0; i < TRAY_MAX; i++) CHECK(tray_add(&t, &s[i]) == 0);
    CHECK(tray_add(&t, &s[i]) == TRAY_FULL && t.count == TRAY_MAX);
    CHECK(tray_add(&t, &s[3]) == TRAY_EXISTS);
    CHECK(tray_find(&t, 100) == TRAY_MAX - 1 && tray_find(&t, 99) == -1);
    CHECK(tray_named(&t, "Test 20") == TRAY_MAX - 1 && tray_named(&t, "test 20") == -1);
    CHECK(tray_remove(&t, tray_find(&t, 100)) == &s[0] && t.count == TRAY_MAX - 1);
    CHECK(tray_remove(&t, 5) == &s[10] && t.symbol[5] == &s[9] && tray_find(&t, 110) == -1);
    /* natural order: 9 comes before 10 */
    strcpy(s[0].name, "Test 10");
    CHECK(tray_add(&t, &s[0]) == 5 && t.symbol[4]->number == 111 && t.symbol[6]->number == 109);

    for (i = 0; i < SYMBOL_EVENTS; i++) {
        e.value = i;
        CHECK(symbol_push(&s[0], &e));
    }
    CHECK(!symbol_push(&s[0], &e));
    for (i = 0; i < SYMBOL_EVENTS; i++) CHECK(symbol_pop(&s[0], &e) && e.value == (unsigned)i);
    CHECK(!symbol_pop(&s[0], &e));
}

/** @brief The setting for the applets, and the order of their symbols. */
static void test_applets(void)
{
    static Symbol s[4];
    static Tray t;
    static const char *const names[4] = { "Alpha", "Clock", "NetStatus", "Zulu" };
    AppletList l;
    char text[APPLETS_SIZE], name[APPLET_NAME_SIZE + 1];
    int i;

    applets_read(" NetStatus , -Clock,, - ,netstatus,Two Words,"
                 "ThisNameIsFarTooLongForTheNameOfASymbol", &l);
    CHECK(l.count == 3 && l.applet[0].on && !l.applet[1].on && l.applet[2].on);
    applets_write(&l, text);
    CHECK(!strcmp(text, "NetStatus,-Clock,Two Words"));
    CHECK(applets_find(&l, "CLOCK") == 1 && applets_find(&l, "Clock2") == -1);
    CHECK(applets_same("\xDChr", "\xFChr") && !applets_same("a\xD7", "a\xF7"));
    CHECK(applets_move(&l, 0, -1) == 0 && applets_move(&l, 2, 1) == 2);
    CHECK(applets_move(&l, 2, -1) == 1 && !strcmp(l.applet[2].name, "Clock") && !l.applet[2].on);
    CHECK(!applets_add(&l, "a,b", 1) && !applets_add(&l, "-a", 1) && !applets_add(&l, "", 1) &&
          !applets_add(&l, "a ", 1) && !applets_add(&l, "clock", 1) && l.count == 3);
    applets_read("", &l);
    CHECK(!l.count);
    applets_write(&l, text);
    CHECK(!*text);

    /* the longest setting just fits */
    for (i = 0; i <= APPLET_MAX; i++) {
        memset(name, 'a' + i, APPLET_NAME_SIZE);
        name[APPLET_NAME_SIZE - 1] = 0;
        CHECK(applets_add(&l, name, 0) == (i < APPLET_MAX));
    }
    applets_write(&l, text);
    CHECK(strlen(text) == APPLETS_SIZE - 1);
    applets_read(text, &l);
    CHECK(l.count == APPLET_MAX && !l.applet[APPLET_MAX - 1].on);

    for (i = 0; i < 4; i++) strcpy(s[i].name, names[i]);
    applets_read("Zulu,Missing,-Clock", &l);
    tray_order(&t, &l);
    for (i = 0; i < 4; i++) CHECK(tray_add(&t, &s[i]) >= 0);
    CHECK(t.symbol[0] == &s[3] && t.symbol[1] == &s[1] && t.symbol[2] == &s[0] && t.symbol[3] == &s[2]);
    CHECK(tray_applet(&t, "zulu") == 0 && tray_applet(&t, "Missing") == -1);
    applets_read("NetStatus,Alpha", &l);
    tray_order(&t, &l);
    CHECK(t.count == 4 && t.symbol[0] == &s[2] && t.symbol[1] == &s[0] && t.symbol[2] == &s[1] && t.symbol[3] == &s[3]);
}

/**
 * @brief The pointers for a list.
 * @param e The applications.
 * @param n Their number, at most 8.
 * @return The pointers, valid until the next call.
 */
static const AppEntry *const *entries(const AppEntry *e, int n)
{
    static const AppEntry *pointer[8];

    while (n--) pointer[n] = e + n;
    return pointer;
}

/** @brief Categories of the start menu. */
static void test_startmenu(void)
{
    static AppEntry e[5];
    AppList l = { APPDB_VERSION, 5, entries(e, 5) };
    int cats[CAT_COUNT];
    short index[5];

    CHECK(startmenu_category("Utility") == CAT_UTILITY && startmenu_category("AudioVideo") == CAT_MEDIA);
    CHECK(startmenu_category("Settings") == CAT_SETTINGS && startmenu_category("Other") == CAT_OTHER);
    CHECK(startmenu_category("Newer") == CAT_OTHER && startmenu_category(NULL) == CAT_OTHER);
    e[0].category = e[2].category = "Game";
    e[3].category = "Office";
    e[3].flags = APPF_NODISPLAY;
    e[4].category = "Game";
    CHECK(startmenu_categories(&l, cats) == 2 && cats[0] == CAT_GAME && cats[1] == CAT_OTHER);
    CHECK(startmenu_apps(&l, CAT_GAME, index, 5) == 3 && index[1] == 2 && index[2] == 4);
    CHECK(startmenu_apps(&l, CAT_GAME, index, 2) == 2);
    CHECK(startmenu_quick(&l, index, 5) == 0);
    e[1].quick = 2;
    e[3].quick = 1;   /* although it is not in the menu */
    CHECK(startmenu_quick(&l, index, 5) == 2 && index[0] == 3 && index[1] == 1);
    CHECK(startmenu_quick(&l, index, 1) == 1);

}

/** @brief Search of the start menu: ranks, order, words, accents. */
static void test_search(void)
{
    static AppEntry e[7];
    AppList l = { APPDB_VERSION, 7, entries(e, 7) };
    short index[7];
    int i;

    for (i = 0; i < 7; i++) e[i].program = "SYS:Tools/Prog";
    e[0].name = "AWeb";
    e[1].name = "Der Editor";
    e[2].name = "Edit";
    e[3].name = "IconEdit";
    e[4].name = "Uhr";
    e[4].generic_name = "Clock";
    e[4].program = "SYS:Utilities/Edits/Clock";
    e[5].name = "\304rger 2";
    e[5].comment = "Kein Editor";
    e[6].name = "Editor X";
    e[6].flags = APPF_NODISPLAY;

    CHECK(startmenu_rank("ed", "Edit") == RANK_START && startmenu_rank("ED", "Der Editor") == RANK_WORD);
    CHECK(startmenu_rank("ed", "IconEdit") == RANK_INSIDE && startmenu_rank("ed", "Uhr") == RANK_NONE);
    CHECK(startmenu_rank("edit der", "Der Editor") == RANK_WORD);
    CHECK(startmenu_rank("edit uhr", "Der Editor") == RANK_NONE);
    CHECK(startmenu_rank("editors", "Editor") == RANK_NONE && startmenu_rank("", "Uhr") == RANK_START);
    CHECK(startmenu_rank("arg", "\304rger") == RANK_START && startmenu_rank("\344", "Arger") == RANK_START);
    CHECK(startmenu_rank("x", "") == RANK_NONE && startmenu_rank(" 2 ", "Teil-2") == RANK_WORD);

    /* start, word, inside, description; not the hidden one and not a drawer */
    CHECK(startmenu_search(&l, "edit", index, 7) == 4);
    CHECK(index[0] == 2 && index[1] == 1 && index[2] == 3 && index[3] == 5);
    CHECK(startmenu_search(&l, "clock", index, 7) == 1 && index[0] == 4);
    CHECK(startmenu_search(&l, "prog aweb", index, 7) == 1 && index[0] == 0);
    CHECK(startmenu_search(&l, "tools", index, 7) == 0);
    CHECK(startmenu_search(&l, "", index, 7) == 6 && index[5] == 5);
    CHECK(startmenu_search(&l, "", index, 3) == 3);
}

/** @brief The applications started last: order, limits, file, lookup. */
static void test_recent(void)
{
    static AppEntry e[4];
    static char text[RECENT_TEXT], longest[RECENT_ID + 1];
    AppList l = { APPDB_VERSION, 4, entries(e, 4) };
    Recent r, again;
    short index[RECENT_MAX];
    char id[2] = "a";
    int i;

    r.count = 0;
    recent_write(&r, text);
    CHECK(!*text && !recent_add(&r, "") && !recent_add(&r, "a\nb") && r.count == 0);
    CHECK(recent_add(&r, "a") && !recent_add(&r, "a") && recent_add(&r, "b") && recent_add(&r, "c"));
    CHECK(recent_add(&r, r.id[2]) && r.count == 3);
    recent_write(&r, text);
    CHECK(!strcmp(text, "a\nc\nb\n"));

    e[0].id = "b";
    e[1].id = "a";
    e[2].id = "x";
    e[3].id = "c";
    e[3].flags = APPF_NODISPLAY;
    CHECK(recent_find(&r, &l, index, RECENT_MAX) == 2 && index[0] == 1 && index[1] == 0);
    CHECK(recent_find(&r, &l, index, 1) == 1 && recent_find(&r, &l, index, 0) == 0);

    /* the oldest one goes; the largest list fits into its text */
    memset(longest, 'x', RECENT_ID);
    CHECK(!recent_add(&r, longest));
    longest[RECENT_ID - 1] = 0;
    for (i = 0; i < RECENT_MAX + 3; i++) {
        longest[0] = id[0] = 'a' + i;
        CHECK(recent_add(&r, longest) && r.id[0][0] == id[0]);
    }
    CHECK(r.count == RECENT_MAX && r.id[RECENT_MAX - 1][0] == 'd');
    recent_write(&r, text);
    CHECK(strlen(text) == RECENT_TEXT - 1);
    recent_parse(&again, text);
    CHECK(again.count == RECENT_MAX && !strcmp(again.id[9], r.id[9]));
    recent_parse(&again, "\n\nq\nq\nw");
    CHECK(again.count == 2 && !strcmp(again.id[1], "w"));
}

/** @brief Scrolling of menus: every item can be reached, nothing else is shown. */
static void test_menuview(void)
{
    MenuView v;
    int count, rows, r, i;

    for (count = 1; count < 30; count++) {
        for (rows = 3; rows < 12; rows++) {
            menuview_init(&v, count, rows);
            CHECK(v.rows <= rows && v.rows <= count);
            for (i = count - 1; i >= 0; i--) {
                int seen = 0;

                menuview_show(&v, i);
                for (r = -1; r <= v.rows; r++) {
                    int item = menuview_item(&v, r);
                    CHECK(item < count);
                    CHECK(item != ITEM_NONE || r < 0 || r >= v.rows);
                    seen += item == i;
                }
                CHECK(seen == 1);
            }
            CHECK(v.top == 0 && !menuview_scroll(&v, ITEM_UP));
            for (i = 0; menuview_scroll(&v, ITEM_DOWN); i++) ;
            CHECK(i == (count > rows ? count - (rows - 2) : 0));
        }
    }
}

/**
 * @brief Stands in for the AmigaDOS pattern: matches the start of the title.
 * @param pattern The start.
 * @param title The title.
 * @return Non-zero if it matches.
 */
static int starts_with(const char *pattern, const char *title)
{
    return !strncmp(pattern, title, strlen(pattern));
}

/** @brief Applications of windows. */
static void test_appmatch(void)
{
    static AppEntry e[4];
    AppList l = { APPDB_VERSION, 4, entries(e, 4) };

    e[0].program = "SYS:Utilities/Clock";
    e[1].program = "Work:Editor/Start";
    e[1].task_name = "EditorMain";
    e[2].program = "NewShell";
    e[2].window_title = "AmigaShell";
    e[3].program = "C:clock";
    CHECK(appmatch_find(&l, "clock", "x", starts_with) == 0);
    CHECK(appmatch_find(&l, "editormain", "x", starts_with) == 1);
    CHECK(appmatch_find(&l, "Start", "x", starts_with) == -1);
    CHECK(appmatch_find(&l, "CON", "AmigaShell 3", starts_with) == 2);
    CHECK(appmatch_find(&l, "", "", starts_with) == -1);
    CHECK(appmatch_find(&l, "Cloc", "", starts_with) == -1);
    CHECK(appmatch_find(NULL, "Clock", "", starts_with) == -1);
}

/** @brief Scaling and mixing of icons. */
static void test_image(void)
{
    static Argb big[IMAGE_MAX * IMAGE_MAX], out[17 * 17];
    const Argb red = 0xFFFF0000U;
    int i, n, w;

    /* small pictures keep their pixels and are centred */
    big[0] = red;
    big[1] = 0xFF00FF00U;
    big[2] = big[3] = 0;
    image_fit(big, 2, 2, out, 16);
    CHECK(out[7 * 16 + 7] == red && out[7 * 16 + 8] == 0xFF00FF00U && !out[8 * 16 + 7]);

    /* one colour stays exactly the same at every size */
    for (i = 0; i < IMAGE_MAX * IMAGE_MAX; i++) big[i] = 0xFFFFC001U;
    for (w = 1; w <= IMAGE_MAX; w += w < 60 ? 1 : 241) {
        image_fit(big, w, w, out, 16);
        for (i = n = 0; i < 256; i++) {
            if (out[i]) {
                CHECK(out[i] == 0xFFFFC001U);
                n++;
            }
        }
        CHECK(n == (w < 16 ? w * w : 256));
    }
    /* sides are kept in proportion */
    image_fit(big, 64, 32, out, 16);
    CHECK(!out[3 * 16] && out[4 * 16] && out[11 * 16 + 15] && !out[12 * 16]);
    image_fit(big, 1000, 1, out, 16);
    CHECK(out[7 * 16] == 0xFFFFC001U);

    /* transparent pixels do not colour the average, empty edges are cut off */
    for (i = 0; i < 64 * 64; i++) big[i] = i % 2 ? red : 0x0000FF00U;
    image_fit(big, 64, 64, out, 16);
    CHECK((out[5 * 16 + 5] & 0xFFFFFF) == 0xFF0000 && out[5 * 16 + 5] >> 24 >= 127);
    for (i = 0; i < 64 * 64; i++) big[i] = 0;
    image_fit(big, 64, 64, out, 16);
    CHECK(!out[0] && !out[8 * 16 + 8]);
    big[63 * 64 + 63] = red;
    image_fit(big, 64, 64, out, 16);
    CHECK(out[7 * 16 + 7] == red);

    /* flat classic icons get square pixels, only the motif counts */
    for (i = 0; i < 64 * 64; i++) big[i] = i < 64 * 32 ? (Argb)i | 0xFF000000U : 0;
    CHECK(image_square_pixels(big, 64, 32) == 64);
    for (i = 0; i < 64 * 64; i++) CHECK(big[i] == ((Argb)(i / 128 * 64 + i % 64) | 0xFF000000U));
    CHECK(image_square_pixels(big, 64, 64) == 64);
    for (i = 0; i < 64 * 128; i++) big[i] = i % 64 < 48 && i < 64 * 31 ? red : 0;
    CHECK(image_square_pixels(big, 64, 40) == 40 && big[0] == red);
    for (i = 0; i < 64 * 128; i++) big[i] = i % 64 < 48 && i < 64 * 30 ? red : 0;
    CHECK(image_square_pixels(big, 64, 40) == 80 && big[59 * 64] == red && !big[60 * 64]);
    for (i = 0; i < 64 * 32; i++) big[i] = 0;
    CHECK(image_square_pixels(big, 64, 32) == 32);

    /* enlarged by whole numbers and centred */
    for (i = 0; i < 4; i++) big[i] = i + 1;
    image_enlarge(big, 2, out, 5);
    CHECK(out[0] == 1 && out[1] == 1 && out[2] == 2 && out[5] == 1 && out[4] == 0 && out[18] == 4 && out[24] == 0);
    image_enlarge(big, 2, out, 3);
    CHECK(out[0] == 1 && out[1] == 2 && out[4] == 4 && out[8] == 0);
    for (n = 0; n <= 100; n++) {
        for (i = 0; i < 256; i++) big[i] = big[i + 256] = i * 0x010101U;
        image_mix(big, big + 256, 256, n);
        for (i = 0; i < 256; i++) CHECK(big[i] == (0xFF000000U | i * 0x010101U));
    }
    big[0] = big[2] = big[4] = 0xFFFF8000U;
    big[1] = big[3] = big[5] = 0x000000FFU;
    image_mix(big, big + 1, 1, 100);
    image_mix(big + 2, big + 3, 1, 0);
    image_mix(big + 4, big + 5, 1, 50);
    CHECK(big[0] == 0xFFFF8000U && big[2] == 0xFF0000FFU && big[4] == 0xFF7F4080U);
    CHECK(image_over(0x00123456U, 0) == 0xFF123456U);
    CHECK(image_over(0xFF123456U, red) == red);
    CHECK(image_over(0xFF000000U, 0x80FFFFFFU) == 0xFF808080U);
}

/**
 * @brief Read a file completely.
 * @param path Its path.
 * @param[out] text The text.
 * @param size Its room.
 */
static void read_file(const char *path, char *text, int size)
{
    FILE *f = fopen(path, "r");

    CHECK(f != NULL);
    text[f ? fread(text, 1, size - 1, f) : 0] = 0;
    if (f) fclose(f);
}

/** @brief Themes. */
static void test_theme(void)
{
    static const char *const files[] = { "Classic95", "Midnight", "Lagoon", "Weave", "Glass", "Dock",
        "DockDark", "Workbench13", "Boing", "Carbon", "Walnut", "Starlight", "Aluminium", "Denim" };
    static char text[8192];
    static Theme none, t, u;
    char path[64];
    const ThemeLook *look = t.look;
    int e, i;

    theme_parse("", &none);
    CHECK(none.bar_margin == 2 && none.bar_spacing == 2 && none.bar_pad_y == 4);
    CHECK(none.menu_margin == 0 && none.menu_pad_y == 3 && none.bar_icon == 16 && none.menu_icon == 16 && none.symbol_size == 16);
    for (e = 0; e < EL_COUNT; e++) {
        for (i = 0; i < COL_COUNT; i++)
            CHECK(none.look[e].color[i] == (e == EL_QUICK && i == COL_BACK ? THEME_NONE : THEME_SCREEN));
        CHECK(!none.look[e].style && none.look[e].pad_x == (e == EL_BADGE ? 1 : 6));
        CHECK(none.look[e].frame >= 0 && none.look[e].frame < FRAME_COUNT);
    }
    CHECK(none.look[EL_HIDDEN].frame == FRAME_FLAT && none.look[EL_ALERT].frame == FRAME_RAISED);

    /* the example describes the look without a theme, also with its keys switched on */
    read_file("themes/Example.theme", text, sizeof text);
    theme_parse(text, &t);
    CHECK(!memcmp(&t, &none, sizeof t));
    for (i = 0; text[i]; i++) {
        if (text[i] == '#' && (!i || text[i - 1] == '\n') && text[i + 1] >= 'A' && text[i + 1] <= 'Z') text[i] = ' ';
    }
    theme_parse(text, &t);
    CHECK(t.suggested.bar_width == 100 && t.suggested.quick == 1);
    CHECK(t.look[EL_ALERT].color[COL_BACK] == 0xF5B446 && t.look[EL_ALERT].color[COL_TEXT] == 0);
    for (e = 0; e < EL_COUNT; e++) {
        for (i = 0; i < COL_COUNT; i++) CHECK(e == EL_ALERT || look[e].color[i] == none.look[e].color[i]);
        CHECK(look[e].frame == none.look[e].frame && look[e].style == none.look[e].style);
        CHECK(look[e].pad_x == (e == EL_BADGE ? 1 : 6));
    }
    CHECK(t.bar_margin == 2 && t.bar_spacing == 2 && t.bar_pad_y == 4 && t.menu_pad_y == 3);
    CHECK(t.bar_icon == 16 && t.menu_icon == 16);
    theme_parse("[Bar]\nIconSize=32\n[Menu]\nIconSize=24\nIconSize=20\n[Clock]\nIconSize=24", &t);
    CHECK(t.bar_icon == 32 && t.menu_icon == 24 && t.symbol_size == 24);
    CHECK(look[EL_MENU].opacity == 100 && look[EL_CONTEXT].opacity == 100);
    theme_parse("[Bar]\nOpacity=5\n[Menu]\nOpacity=70\nOpacity=x\n[ContextMenu]\nOpacity=900\nOpacity=0", &t);
    CHECK(look[EL_MENU].opacity == 70 && look[EL_CONTEXT].opacity == 0 && look[EL_BAR].opacity == 100);
    CHECK(look[EL_SELECTED].opacity == 100 && look[EL_CONTEXT_SELECTED].opacity == 100);
    CHECK(look[EL_CONTEXT].color[COL_BACK] == THEME_SCREEN && look[EL_CLOCK].opacity == 100);
    /* the opacity follows the colour */
    theme_parse("[WindowButton]\nBackground=#112233\nOpacity=30\n[ActiveButton]\nBackground=#010203\n"
                "[HiddenButton]\nText=#FFFFFF\n[Clock]\nBackground=#445566\nOpacity=0\n"
                "[MenuSelected]\nBackground=#030303\nOpacity=60\n[ContextMenu]\nBackground=#040404\n"
                "[Hint]\nOpacity=5", &t);
    CHECK(look[EL_BUTTON].opacity == 30 && look[EL_HIDDEN].opacity == 30 && look[EL_ACTIVE].opacity == 100);
    CHECK(look[EL_ALERT].opacity == 100 && look[EL_HINT].opacity == 100 && look[EL_START].opacity == 100);
    CHECK(look[EL_CLOCK].color[COL_BACK] == THEME_NONE && look[EL_CONTEXT_SELECTED].opacity == 60);

    /* one colour is enough, the rest follows; what has to stand out does not */
    theme_parse(" [bar] \r\nbackground = #102030\r\nText=#ffFFfe\nPaddingX=8\nPaddingY=99", &t);
    CHECK(look[EL_BAR].color[COL_BACK] == 0x102030 && look[EL_BAR].color[COL_LIGHT] == 0x7B848D);
    CHECK(look[EL_BAR].color[COL_DARK] == 0x070E15 && look[EL_BAR].color[COL_EFFECT] == 0x070E15);
    CHECK(look[EL_ACTIVE].color[COL_BACK] == 0x102030 && look[EL_MENU].color[COL_TEXT] == 0xFFFFFE);
    CHECK(look[EL_ALERT].color[COL_BACK] == THEME_SCREEN && look[EL_ALERT].color[COL_TEXT] == THEME_SCREEN);
    CHECK(look[EL_SELECTED].color[COL_BACK] == THEME_SCREEN && look[EL_SELECTED].color[COL_TEXT] == THEME_SCREEN);
    CHECK(look[EL_CONTEXT].color[COL_BACK] == THEME_SCREEN && look[EL_CONTEXT].pad_x == 8);
    CHECK(t.bar_pad_y == THEME_SPACE_MAX);

    /* styles, frames, and what cannot be used */
    theme_parse("Frame=none\n[None]\nFrame=none\n[WindowButton]\nStyle=Bold, shadow  odd\nFrame=double\n"
                "Text=#12345\nLight=#12345G\n[ActiveButton]\nStyle=plain\nFrame=big\nPaddingX=x\n"
                "[MenuSelected\nStyle=italic\n[HiddenButton]\nMargin=9\nStyle", &t);
    CHECK(look[EL_BUTTON].style == (STYLE_BOLD | STYLE_SHADOW) && look[EL_BUTTON].frame == FRAME_DOUBLE);
    CHECK(look[EL_BUTTON].color[COL_TEXT] == THEME_SCREEN && look[EL_BUTTON].color[COL_LIGHT] == THEME_SCREEN);
    CHECK(!look[EL_ACTIVE].style && look[EL_ACTIVE].frame == FRAME_DOUBLE && look[EL_ACTIVE].pad_x == 6);
    CHECK(look[EL_HIDDEN].style == look[EL_BUTTON].style && look[EL_HIDDEN].frame == FRAME_FLAT);
    CHECK(!look[EL_SELECTED].style && look[EL_START].frame == FRAME_RAISED && t.bar_margin == 2);

    /* pictures, and what lets them through */
    theme_parse("[Bar]\nPattern= Patterns/A b.iff \nBackground=none\n[Menu]\nPattern=x\nPattern=\nBackground=none\n"
                "[WindowButton]\nBackground=None\n[ActiveButton]\nBackground=#010203\n"
                "[ContextMenu]\nBackground=none\nText=none", &t);
    CHECK(!strcmp(t.bar_pattern, "Patterns/A b.iff") && !t.menu_pattern[0]);
    CHECK(look[EL_BAR].color[COL_BACK] == THEME_SCREEN && look[EL_MENU].color[COL_BACK] == THEME_SCREEN);
    CHECK(look[EL_CONTEXT].color[COL_BACK] == THEME_SCREEN && look[EL_CONTEXT].color[COL_TEXT] == THEME_SCREEN);
    CHECK(look[EL_BUTTON].color[COL_BACK] == THEME_NONE && look[EL_BUTTON].color[COL_DARK] == THEME_SCREEN);
    CHECK(look[EL_HIDDEN].color[COL_BACK] == THEME_NONE && look[EL_ACTIVE].color[COL_BACK] == 0x010203);
    CHECK(look[EL_ALERT].color[COL_BACK] == THEME_SCREEN && look[EL_START].color[COL_BACK] == THEME_NONE);

    /* without a colour of its own an element has the pattern of the bar */
    theme_parse("[Bar]\nPattern=x\nBackground=#102030\n[ActiveButton]\nBackground=#010203", &t);
    CHECK(look[EL_BAR].color[COL_BACK] == 0x102030 && look[EL_MENU].color[COL_BACK] == 0x102030);
    CHECK(look[EL_START].color[COL_BACK] == THEME_NONE && look[EL_CLOCK].color[COL_BACK] == THEME_NONE);
    CHECK(look[EL_BUTTON].color[COL_BACK] == THEME_NONE && look[EL_HIDDEN].color[COL_BACK] == THEME_NONE);
    CHECK(look[EL_ACTIVE].color[COL_BACK] == 0x010203 && look[EL_SELECTED].color[COL_BACK] == THEME_SCREEN);
    CHECK(look[EL_ALERT].color[COL_BACK] == THEME_SCREEN);
    theme_parse("[Bar]\nPattern=x\n[WindowButton]\nBackground=#040506", &t);
    CHECK(look[EL_HIDDEN].color[COL_BACK] == 0x040506 && look[EL_START].color[COL_BACK] == THEME_NONE);

    /* the text field of the search */
    CHECK(none.look[EL_SEARCH].frame == FRAME_RAISED && !none.search_pattern[0]);
    theme_parse("[Menu]\nBackground=#646464\nText=#000000\nOpacity=50\nFrame=flat\nCursor=#010101", &t);
    CHECK(look[EL_SEARCH].color[COL_BACK] == 0xC1C1C1 && look[EL_SEARCH].color[COL_TEXT] == 0);
    CHECK(look[EL_SEARCH].opacity == 100 && look[EL_SEARCH].frame == FRAME_RAISED);
    CHECK(look[EL_SEARCH].color[COL_CURSOR] == THEME_SCREEN && look[EL_MENU].color[COL_CURSOR] == THEME_SCREEN);
    theme_parse("[Bar]\nBackground=#646464\nText=#FFFFFF\n[SearchField]\nCursor=#FF0000\nPattern=a.iff", &t);
    CHECK(look[EL_SEARCH].color[COL_BACK] == 0x414141 && look[EL_SEARCH].color[COL_TEXT] == 0xFFFFFF);
    CHECK(look[EL_SEARCH].color[COL_CURSOR] == 0xFF0000 && !strcmp(t.search_pattern, "a.iff"));
    theme_parse("[Menu]\nText=#FFFFFF", &t);
    CHECK(look[EL_SEARCH].color[COL_BACK] == THEME_SCREEN && look[EL_SEARCH].color[COL_TEXT] == THEME_SCREEN);
    theme_parse("[Menu]\nText=#FFFFFF\n[SearchField]\nBackground=none", &t);
    CHECK(look[EL_SEARCH].color[COL_BACK] == THEME_NONE && look[EL_SEARCH].color[COL_TEXT] == 0xFFFFFF);

    /* the selected row of a context menu */
    theme_parse("[ContextMenu]\nBackground=#FFFFFF\nText=#000001", &t);
    CHECK(look[EL_CONTEXT_SELECTED].color[COL_BACK] == 1);
    CHECK(look[EL_CONTEXT_SELECTED].color[COL_TEXT] == 0xFFFFFF);
    theme_parse("[ContextMenu]\nBackground=#FFFFFF\n[MenuSelected]\nBackground=#000080", &t);
    CHECK(look[EL_CONTEXT_SELECTED].color[COL_BACK] == 0x80);

    for (i = 0; i < 6; i++) {
        sprintf(path, "themes/%s.theme", files[i]);
        read_file(path, text, sizeof text);
        theme_parse(text, &t);
        theme_parse(text, &u);
        CHECK(!memcmp(&t, &u, sizeof t) && memcmp(&t, &none, sizeof t));
        for (e = 0; e < EL_COUNT; e++) CHECK(look[e].color[COL_BACK] != look[e].color[COL_TEXT] ||
                                             look[e].color[COL_TEXT] == THEME_SCREEN || look[e].opacity < 100);
    }

    /* quick launch buttons and the mark of running applications */
    CHECK(none.marker == MARKER_NONE && none.marker_size == 2 && none.look[EL_QUICK].frame == FRAME_NONE);
    theme_parse("[Bar]\nBackground=#102030\n[Marker]\nShape=dot\nShape=x\nBackground=#FF0000\nOpacity=5", &t);
    CHECK(t.marker == MARKER_DOT && t.marker_size == 4 && t.look[EL_MARKER].opacity == 100);
    CHECK(look[EL_MARKER].color[COL_BACK] == 0xFF0000 && look[EL_QUICK].color[COL_BACK] == THEME_NONE);
    theme_parse("[Marker]\nSize=0\nShape=Line\nBackground=none\n[QuickLaunch]\nBackground=#102030\nFrame=flat", &t);
    CHECK(t.marker == MARKER_LINE && t.marker_size == 1 && look[EL_MARKER].color[COL_BACK] == THEME_SCREEN);
    CHECK(look[EL_QUICK].color[COL_BACK] == 0x102030 && look[EL_QUICK].frame == FRAME_FLAT);

    /* the window switcher follows the menu */
    theme_parse("[Bar]\nBackground=#102030\n[Menu]\nPattern=x\nBackground=#405060\nOpacity=40\nFrame=double\nStyle=bold\n"
                "[MenuSelected]\nBackground=#010203", &t);
    CHECK(look[EL_SWITCHER].color[COL_BACK] == THEME_NONE && look[EL_SWITCHER].opacity == 40);
    CHECK(look[EL_SWITCHER].frame == FRAME_DOUBLE && look[EL_SWITCHER].style == STYLE_BOLD);
    CHECK(look[EL_SWITCHER_SELECTED].color[COL_BACK] == 0x010203);
    theme_parse("[Menu]\nBackground=#405060\nOpacity=40", &t);
    CHECK(look[EL_SWITCHER].color[COL_BACK] == 0x405060 && look[EL_SWITCHER].opacity == 40);
    theme_parse("[Menu]\nPattern=x\nOpacity=40\n[Switcher]\nBackground=#405060\nFrame=flat", &t);
    CHECK(look[EL_SWITCHER].color[COL_BACK] == 0x405060 && look[EL_SWITCHER].opacity == 100);
    CHECK(look[EL_SWITCHER].frame == FRAME_FLAT);

    /* the number of windows: what is not given comes from its button */
    theme_parse("[Bar]\nBackground=#102030\nText=#FFFFFF\n[Badge]\nShape=round\nOpacity=20", &t);
    CHECK(t.badge_visible && t.badge_round && t.look[EL_BADGE].pad_x == 2 && t.look[EL_BADGE].opacity == 100);
    CHECK(t.look[EL_BADGE].color[COL_BACK] == THEME_SCREEN && t.look[EL_BADGE].color[COL_TEXT] == THEME_SCREEN);
    theme_parse("[Badge]\nBackground=#102030\nPaddingX=4", &t);
    CHECK(t.look[EL_BADGE].color[COL_TEXT] == 0xFFFFFF && t.look[EL_BADGE].pad_x == 4 && !t.badge_round);
    theme_parse("[Badge]\nVisible=No\nVisible=x\n[Clock]\nVisible=yes", &t);
    CHECK(!t.badge_visible);
    theme_parse("[Badge]\nText=#FFFFFF\nFrame=flat", &t);
    CHECK(t.look[EL_BADGE].color[COL_BACK] == 0 && t.look[EL_BADGE].frame == FRAME_FLAT);
    theme_parse("[Badge]\nBackground=none\nStyle=outline", &t);
    CHECK(t.look[EL_BADGE].color[COL_BACK] == THEME_NONE && t.look[EL_BADGE].color[COL_TEXT] == THEME_SCREEN);
}

/** @brief The number on a button stays inside its area, whatever the theme wants. */
static void test_badge(void)
{
    static Theme t;
    Badge b;
    int n, y;

    theme_parse("", &t);
    badge_make(&b, 1, 0, &t);
    CHECK(b.width == 5 && b.height == 7 && b.text[1] == 0x20000000UL && b.area[0] == 0xF8000000UL);
    badge_make(&b, 200, 1, &t);
    CHECK(b.width == 13 && b.height == 9);
    for (n = 0; n < 2 * 2 * 16 * FRAME_COUNT * 4; n++) {
        static const int counts[] = { 0, 7, 10, 99 };
        int i = n;
        unsigned long seen = 0;

        t.badge_round = i & 1, i >>= 1;
        t.look[EL_BADGE].style = i & 15, i >>= 4;
        t.look[EL_BADGE].frame = i % FRAME_COUNT, i /= FRAME_COUNT;
        t.look[EL_BADGE].pad_x = i & 1 ? THEME_SPACE_MAX : t.badge_round + 1;
        badge_make(&b, counts[i >> 1 & 3], i & 1, &t);
        CHECK(b.width <= BADGE_WIDTH && b.height <= BADGE_ROWS && (!t.badge_round || b.width >= b.height));
        for (y = 0; y < BADGE_ROWS; y++) {
            unsigned long edge = b.light[y] | b.dark[y];

            seen |= b.area[y];
            CHECK(!((b.text[y] | edge) & ~b.area[y]) && !(b.text[y] & (b.effect[y] | edge)));
            CHECK(!(b.effect[y] & ~b.area[y]) && !(b.light[y] & b.dark[y]) && b.area[y] <= 0xFFFFFFFFUL);
        }
        CHECK(seen == (b.width == 32 ? 0xFFFFFFFFUL : 0xFFFFFFFFUL & ~(0xFFFFFFFFUL >> b.width)));
    }
}

/** @brief The window switcher: everything has a place, and each place is found again. */
static void test_switcher(void)
{
    SwitchLayout l;
    Box b;
    int n, i, k;
    static const int screens[][2] = { { 320, 200 }, { 480, 210 }, { 1440, 1000 } };

    for (k = 0; k < 3; k++) {
        for (n = 1; n <= WINLIST_MAX; n++) {
            switch_layout(&l, n, 32, 200, 14, screens[k][0], screens[k][1]);
            CHECK(l.count == n || (!k && l.count > 30));
            CHECK(l.width <= screens[k][0] && l.height <= screens[k][1] && l.width >= 200);
            CHECK(l.columns * l.rows >= l.count && l.columns * (l.rows - 1) < l.count && l.cell >= 34);
            for (i = 0; i < l.count; i++) {
                switch_box(&l, i, &b);
                CHECK(b.x >= 0 && b.x + b.w <= l.width && b.y + b.h <= l.title.y);
                CHECK(switch_hit(&l, b.x, b.y) == i && switch_hit(&l, b.x + b.w - 1, b.y + b.h - 1) == i);
            }
        }
    }
    switch_layout(&l, 7, 32, 100, 14, 200, 400);
    CHECK(l.cell == 48 && l.columns == 4 && l.rows == 2 && l.left == 0 && l.height == 110);
    CHECK(switch_hit(&l, 191, 95) == -1 && switch_hit(&l, 0, 96) == -1 && switch_hit(&l, -1, 0) == -1);
    CHECK(switch_row(&l, 1, 1) == 5 && switch_row(&l, 3, 1) == 6 && switch_row(&l, 5, 1) == 5);
    CHECK(switch_row(&l, 6, -1) == 2 && switch_row(&l, 2, -1) == 2);
    switch_layout(&l, 1, 32, 900, 14, 10, 10);
    CHECK(l.count == 1 && l.columns == 1 && l.rows == 1);
}

/** @brief Settings file. */
static void test_settings(void)
{
    static char text[500], again[500];
    Settings s, t;
    int n;

    settings_defaults(&s);
    settings_parse("", &s);
    CHECK(s.on_top && !s.auto_hide && s.interval == 250 && s.button_content == SETTING_THEME &&
          s.bar_width == SETTING_THEME && s.bar_position == SETTING_THEME && s.menu_icons == SETTING_THEME &&
          s.button_width == SETTING_THEME && !strcmp(s.font, "theme"));
    CHECK(s.clock && !s.clock_date && s.hints && s.quick == SETTING_THEME && s.symbols && s.attention && s.switcher && s.recent && s.recent_count == 5 && !strcmp(s.menu_key, "ctrl esc") &&
          !strcmp(s.window_key, "ctrl tab"));
    settings_parse("MenuKey = alt f1 \n", &s);
    CHECK(!strcmp(s.menu_key, "alt f1"));
    settings_parse("MenuKey=1234567890123456789012345678901234567890123456789012345678901234", &s);
    CHECK(!strcmp(s.menu_key, "alt f1"));
    settings_parse("applets = NetStatus,-Two Words", &s);
    CHECK(!strcmp(s.applets, "NetStatus,-Two Words"));
    settings_parse("MenuKey=", &s);
    CHECK(!s.menu_key[0]);
    settings_parse("# AlwaysOnTop=yes\n; x\n\n alwaysontop = No \r\nINTERVAL=1000\n"
                   "MenuIcons=off\nNew=1\nButtonIcons\nButtonWidth=30\nclock=no\nClockDate=yes", &s);
    CHECK(!s.on_top && s.interval == 1000 && s.button_content == SETTING_THEME && !s.menu_icons);
    CHECK(s.button_width == 30 && !s.clock && s.clock_date);
    /* unusable values change nothing, numbers are limited */
    settings_parse("AlwaysOnTop=maybe\nInterval=\nButtonWidth=-5\nMenuIcons=\n=\n=yes\n", &s);
    CHECK(!s.on_top && s.interval == 1000 && s.button_width == 30 && !s.menu_icons);
    settings_parse("Interval=99999999999999999999\nButtonWidth=0\nMenuIcons=TRUE", &s);
    CHECK(s.interval == INTERVAL_MAX && s.button_width == BUTTON_WIDTH_MIN && s.menu_icons);

    /* words, and the switch of older files */
    settings_parse("ButtonContent=Icons\nBarWidth=5\nBarPosition = RIGHT \n", &s);
    CHECK(s.button_content == CONTENT_ICONS && s.bar_width == BAR_WIDTH_MIN);
    CHECK(s.bar_position == POSITION_RIGHT);
    settings_parse("ButtonContent=\nBarPosition=top", &s);
    CHECK(s.button_content == CONTENT_ICONS && s.bar_position == POSITION_RIGHT);
    settings_parse("BarWidth= Auto", &s);
    CHECK(s.bar_width == BAR_WIDTH_AUTO);
    CHECK(settings_write("BarWidth=50\n", &s, text, sizeof text) && !strncmp(text, "BarWidth=auto\n", 14));
    settings_merge(&s, &s);
    CHECK(s.bar_width == BAR_WIDTH_AUTO);
    settings_parse("BarWidth=0", &s);
    CHECK(s.bar_width == BAR_WIDTH_MIN);
    settings_parse("ButtonIcons=no", &s);
    CHECK(s.button_content == CONTENT_TEXT);
    CHECK(settings_write("ButtonIcons=no\n", &s, text, sizeof text));
    CHECK(!strncmp(text, "ButtonContent=text\n", 19) && !strstr(text, "ButtonIcons"));
    settings_parse("ButtonIcons=yes", &s);
    CHECK(s.button_content == CONTENT_BOTH);

    settings_parse("QuickLaunch=Merged", &s);
    CHECK(s.quick == QUICK_MERGED);
    CHECK(settings_write("QuickLaunch=on\n", &s, text, sizeof text) && !strncmp(text, "QuickLaunch=merged\n", 19));
    settings_parse("QuickLaunch=on\nQuickLaunch=x", &s);
    CHECK(s.quick == QUICK_AREA);
    settings_parse("QuickLaunch=0", &s);
    CHECK(s.quick == QUICK_OFF);

    /* writing keeps comments and unknown keys */
    settings_defaults(&s);
    s.interval = 9999;
    s.menu_icons = 0;
    CHECK(settings_write("# mine\n interval = 7 \nNew=x\n\nMENUICONS=1", &s, text, sizeof text));
    CHECK(!strcmp(text, "# mine\nInterval=5000\nNew=x\n\nMenuIcons=no\n"
                        "AlwaysOnTop=yes\nButtonContent=theme\nButtonWidth=theme\n"
                        "Clock=yes\nClockDate=no\nMenuKey=ctrl esc\nHints=yes\n"
                        "RecentApps=yes\nRecentCount=5\nWindowKey=ctrl tab\nQuickLaunch=theme\nAutoHide=no\nFont=theme\nSymbols=yes\nAttention=yes\n"
                        "BarWidth=theme\nBarPosition=theme\nTheme=\nApplets=\nProgramIcons=yes\nGroupWindows=theme\nSwitcher=yes\n"));
    settings_defaults(&s);
    settings_parse(text, &s);
    CHECK(s.interval == INTERVAL_MAX && !s.menu_icons && s.on_top);
    CHECK(settings_write(text, &s, again, sizeof again) && !strcmp(text, again));
    n = strlen(text);
    CHECK(!settings_write("", &s, again, 0) && !settings_write(text, &s, again, n));
    CHECK(settings_write(text, &s, again, n + 1));

    /* what the theme suggests: only some keys, the user's setting counts more */
    settings_defaults(&t);
    settings_suggest("BarWidth=60\nBarPosition=right", &t);
    CHECK(t.bar_width == 60 && t.bar_position == SETTING_THEME);
    settings_suggest("BarPosition=center", &t);
    settings_suggest("GroupWindows=Always", &t);
    CHECK(t.group == GROUP_ALWAYS);
    settings_suggest("Interval=1000", &t);
    settings_suggest("Theme=x", &t);
    settings_suggest("#QuickLaunch=yes", &t);
    settings_suggest("QuickLaunch=no", &t);
    settings_suggest("Font=topaz/8", &t);
    CHECK(t.interval == 250 && !t.theme[0] && !t.quick);
    settings_defaults(&s);
    settings_parse("ButtonWidth=30\nButtonWidth=Theme\nInterval=theme\nFont=Theme\nMenuIcons=no", &s);
    CHECK(s.button_width == SETTING_THEME && s.interval == 250);
    settings_merge(&s, &t);
    CHECK(s.bar_width == 60 && s.bar_position == POSITION_CENTER && !s.quick && !strcmp(s.font, "topaz/8"));
    CHECK(s.button_width == 20 && s.button_content == CONTENT_BOTH && !s.menu_icons);
    /* width and place belong together */
    settings_defaults(&s);
    settings_parse("BarWidth=80\nQuickLaunch=yes\nFont=", &s);
    settings_merge(&s, &t);
    CHECK(s.bar_width == 80 && s.bar_position == POSITION_LEFT && s.quick && !s.font[0]);
    settings_defaults(&s);
    settings_parse("BarPosition=right", &s);
    settings_merge(&s, &t);
    CHECK(s.bar_position == POSITION_CENTER);
    settings_defaults(&s);
    settings_merge(&s, &s);
    CHECK(s.bar_width == 100 && s.bar_position == POSITION_LEFT && s.quick && s.menu_icons && !s.font[0]);

    CHECK(settings_font("helvetica.font/13", text, sizeof text) == 13);
    CHECK(!strcmp(text, "helvetica.font"));
    CHECK(settings_font("XEN/99999999999", text, sizeof text) == FONT_MAX && !strcmp(text, "XEN.font"));
    CHECK(settings_font("a/b.FONT/1", text, sizeof text) == FONT_MIN && !strcmp(text, "a/b.font"));
    CHECK(!settings_font("", text, sizeof text) && !settings_font("topaz", text, sizeof text));
    CHECK(!settings_font("/8", text, sizeof text) && !settings_font(".font/8", text, sizeof text));
    CHECK(!settings_font("topaz/", text, sizeof text) && !settings_font("topaz/8x", text, sizeof text));
    CHECK(!settings_font("topaz/8", text, 10) && settings_font("topaz/8", text, 11) == 8);

    CHECK(settings_interval(-1) == INTERVAL_MIN && settings_interval(100) == 100);
}

/** @brief Time formats lose their seconds and nothing else. */
static void test_timeformat(void)
{
    static const char *const pairs[][2] = {
        { "%H:%M:%S", "%H:%M" }, { "%H:%M", "%H:%M" }, { "%q.%M.%S Uhr", "%q.%M Uhr" },
        { "%I:%M:%S %p", "%I:%M %p" }, { "%X", "%H:%M" }, { "%T", "%H:%M" },
        { "%r", "%I:%M %p" }, { "%Hh%M", "%Hh%M" }, { "%S", "" }, { "", "" }, { "%", "%" }
    };
    char out[32];
    unsigned i;

    for (i = 0; i < sizeof pairs / sizeof *pairs; i++) {
        timeformat_no_seconds(pairs[i][0], out, sizeof out);
        CHECK(!strcmp(out, pairs[i][1]));
    }
    timeformat_no_seconds("%H:%M", out, 5);
    CHECK(!strcmp(out, "%H:"));
}

/** @brief Dates, weekdays and changing the month. */
static void test_calendar(void)
{
    int y, m, d, year = CALENDAR_MIN_YEAR, month = 1, day = 1;
    long n, first = calendar_days(CALENDAR_MIN_YEAR, 1, 1);

    /* every day of all years, in both directions */
    for (n = first; year <= CALENDAR_MAX_YEAR; n++) {
        calendar_date(n, &y, &m, &d);
        if (y != year || m != month || d != day) break;
        if (d == 1 && calendar_days(y, m, d) != n) break;
        if (++day > calendar_length(year, month)) {
            day = 1;
            if (++month > 12) month = 1, year++;
        }
    }
    CHECK(year == CALENDAR_MAX_YEAR + 1);
    CHECK(calendar_days(1978, 1, 1) == 0 && calendar_days(2000, 3, 1) == 8095);
    CHECK(calendar_length(1900, 2) == 28 && calendar_length(2000, 2) == 29);
    CHECK(calendar_length(2026, 2) == 28 && calendar_length(2028, 2) == 29);

    /* 1 December 2026 is a Tuesday, 1 January 1900 was a Monday */
    CHECK(calendar_column(2026, 12, 0) == 2 && calendar_column(2026, 12, 1) == 1);
    CHECK(calendar_column(2026, 12, 6) == 3);
    CHECK(calendar_column(1900, 1, 0) == 1 && calendar_column(1900, 1, 1) == 0);

    y = 2026, m = 12;
    calendar_move(&y, &m, 1);
    CHECK(y == 2027 && m == 1);
    calendar_move(&y, &m, -13);
    CHECK(y == 2025 && m == 12);
    y = CALENDAR_MIN_YEAR, m = 3;
    calendar_move(&y, &m, -12);
    CHECK(y == CALENDAR_MIN_YEAR && m == 1);
    y = CALENDAR_MAX_YEAR, m = 12;
    calendar_move(&y, &m, 1);
    CHECK(y == CALENDAR_MAX_YEAR && m == 12);
}

/** @brief The built-in icons: complete, and with the menu's order. */
static void test_motifs(void)
{
    Argb out[MOTIF_SIZE * MOTIF_SIZE + 1];
    int m, i;

    CHECK(MOTIF_RUN - MOTIF_UTILITY == CAT_COUNT);
    CHECK(MOTIF_CATSETTINGS - MOTIF_UTILITY == CAT_SETTINGS);
    for (m = 0; m < MOTIF_COUNT; m++) {
        int opaque = 0;

        for (i = 0; i <= MOTIF_SIZE * MOTIF_SIZE; i++) out[i] = 1;
        motif_pixels(m, out);
        for (i = 0; i < MOTIF_SIZE * MOTIF_SIZE; i++) {
            /* less than half opaque: not drawn with few colours */
            CHECK(!out[i] || out[i] >> 24 == 255 || (m == MOTIF_START && out[i] >> 31 == 0));
            opaque += out[i] != 0;
        }
        CHECK(opaque > 80 && out[i] == 1);
    }
    /* the larger sizes of the themes */
    for (m = 0; m < 2 * MOTIF_COUNT; m++) {
        static Argb large[32 * 32 + 1];
        int size = m < MOTIF_COUNT ? 24 : 32, opaque = 0;

        large[size * size] = 1;
        CHECK(motif_large(m % MOTIF_COUNT, size, large));
        for (i = 0; i < size * size; i++) {
            CHECK(!large[i] || large[i] >> 24 == 255);
            opaque += large[i] != 0;
        }
        CHECK(opaque > size * size / 3 && large[i] == 1);
    }
    CHECK(!motif_large(MOTIF_START, MOTIF_SIZE, out));
}

/** @brief The tooltypes of an icon: brackets, pictures of NewIcons, limits. */
static void test_tooltypes(void)
{
    static ToolTypes t;
    static char longest[TOOLTYPE_SIZE + 2], text[1000];
    char marker[] = "*** DON'T EDIT THE FOLLOWING LINES!! ***";
    char *icon[] = { "DONOTWAIT", "(CLICK=SYS:Prefs/Time)", " ", "()", "(a)(b)", " ", marker, "IM1=(x)", "IM2=y", NULL };
    char *array[20], *many[TOOLTYPE_MAX + 2];
    unsigned long pointers, size;
    int i;

    CHECK(tooltypes_read(&t, NULL) && !t.count);
    CHECK(tooltypes_read(&t, icon) && t.count == 5);
    CHECK(t.line[0].on && !t.line[1].on && !strcmp(t.line[1].text, "CLICK=SYS:Prefs/Time"));
    CHECK(!strcmp(t.line[2].text, " ") && t.line[2].on && !*t.line[3].text && !t.line[4].on);
    /* switch one on, change and add others; the pictures stay at the end */
    t.line[1].on = 1;
    tooltypes_set(&t.line[0], "(DONOTWAIT)");
    CHECK(!t.line[0].on && !strcmp(t.line[0].text, "DONOTWAIT"));
    tooltypes_remove(&t, 2);
    CHECK(tooltypes_add(&t) == 4 && t.line[4].on);
    tooltypes_set(&t.line[4], "INTERVAL=3");
    size = tooltypes_room(&t, icon, &pointers);
    CHECK(size <= sizeof text && pointers == 10);
    tooltypes_write(&t, icon, array, text);
    CHECK(!strcmp(array[0], "(DONOTWAIT)") && !strcmp(array[1], "CLICK=SYS:Prefs/Time"));
    CHECK(!strcmp(array[2], "(a)(b)") && !strcmp(array[3], "INTERVAL=3"));
    CHECK(array[4] == icon[5] && array[5] == marker && array[7] == icon[8] && !array[8]);
    CHECK(!tooltypes_same(array, icon) && tooltypes_same(icon, icon) && !tooltypes_same(icon, NULL));
    /* nothing changed */
    icon[3] = "X";
    CHECK(tooltypes_read(&t, icon));
    tooltypes_write(&t, icon, array, text);
    CHECK(tooltypes_same(array, icon));
    t.count = 0;
    tooltypes_write(&t, NULL, array, text);
    CHECK(!array[0] && tooltypes_same(array, NULL));
    /* what does not fit is refused instead of lost */
    memset(longest, 'x', TOOLTYPE_SIZE);
    icon[0] = longest;
    CHECK(!tooltypes_read(&t, icon));
    longest[TOOLTYPE_SIZE - 1] = 0;
    CHECK(tooltypes_read(&t, icon) && !strcmp(t.line[0].text, longest));
    for (i = 0; i <= TOOLTYPE_MAX; i++) many[i] = "a";
    many[TOOLTYPE_MAX + 1] = NULL;
    CHECK(!tooltypes_read(&t, many));
    many[TOOLTYPE_MAX] = NULL;
    CHECK(tooltypes_read(&t, many) && tooltypes_add(&t) == -1);
    tooltypes_remove(&t, TOOLTYPE_MAX);
    CHECK(t.count == TOOLTYPE_MAX);
}

/**
 * @brief Run all tests.
 * @return 0 if all checks passed.
 */
int main(void)
{
    test_winlist();
    test_groups();
    test_together();
    test_next();
    test_layout();
    test_tray();
    test_applets();
    test_tooltypes();
    test_startmenu();
    test_search();
    test_menuview();
    test_recent();
    test_appmatch();
    test_image();
    test_motifs();
    test_settings();
    test_theme();
    test_badge();
    test_switcher();
    test_timeformat();
    test_calendar();
    puts(failed ? "FAILED" : "all tests passed");
    return failed != 0;
}
