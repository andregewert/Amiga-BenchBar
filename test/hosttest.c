/**
 * @file hosttest.c
 * @brief Host test of the portable modules (window list, layout, start menu).
 */
#include <stdio.h>
#include <string.h>

#include "layout.h"
#include "startmenu.h"
#include "winlist.h"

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

/** @brief Buttons stay on the bar and do not overlap, whatever the size. */
static void test_layout(void)
{
    static Layout l;
    int width, n, i;

    for (width = 60; width <= 1920; width += 31) {
        for (n = 0; n <= WINLIST_MAX; n++) {
            layout_compute(&l, width, 20, 50, 160, n);
            CHECK(l.count <= n);
            for (i = 0; i < l.count; i++) {
                const Box *b = &l.button[i];
                CHECK(b->w >= b->h && b->w <= 160 && b->x + b->w <= width);
                CHECK(b->y + b->h <= 20);
                CHECK(b->x >= (i ? b[-1].x + b[-1].w : l.start.x + l.start.w));
                CHECK(layout_hit(&l, b->x, b->y) == i);
                CHECK(layout_hit(&l, b->x + b->w, b->y) != i);
            }
        }
    }
    layout_compute(&l, 640, 20, 50, 160, 2);
    CHECK(l.count == 2 && l.button[0].w == 160);
    CHECK(layout_hit(&l, 10, 10) == LAYOUT_START);
    CHECK(layout_hit(&l, 639, 10) == LAYOUT_NONE);
}

/** @brief Categories of the start menu. */
static void test_startmenu(void)
{
    static AppEntry e[5];
    AppList l = { 5, e };
    int cats[CAT_COUNT];
    short index[5];

    CHECK(startmenu_category("TextEditor;Utility;") == CAT_UTILITY);
    CHECK(startmenu_category("Video") == CAT_MEDIA);
    CHECK(startmenu_category("Util;Games;") == CAT_OTHER && startmenu_category(NULL) == CAT_OTHER);
    e[0].categories = "Game;";
    e[2].categories = "X;Game;Utility;";
    e[3].categories = "Office;";
    e[3].flags = APPF_NODISPLAY;
    e[4].categories = "Game";
    CHECK(startmenu_categories(&l, cats) == 2 && cats[0] == CAT_GAME && cats[1] == CAT_OTHER);
    CHECK(startmenu_apps(&l, CAT_GAME, index, 5) == 3 && index[1] == 2 && index[2] == 4);
    CHECK(startmenu_apps(&l, CAT_GAME, index, 2) == 2);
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
 * @brief Run all tests.
 * @return 0 if all checks passed.
 */
int main(void)
{
    test_winlist();
    test_layout();
    test_startmenu();
    test_menuview();
    puts(failed ? "FAILED" : "all tests passed");
    return failed != 0;
}
