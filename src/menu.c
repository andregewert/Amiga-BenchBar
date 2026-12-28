/**
 * @file menu.c
 * @brief Windows of the start menu.
 *
 * The search uses the window of the submenu, which covers the other one then. That
 * one stays open and active, so no key gets lost while typing.
 */
#include <exec/types.h>
#include <devices/inputevent.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <intuition/screens.h>

#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>

#include <string.h>

#include "draw.h"
#include "icons.h"
#include "locale.h"
#include "menu.h"
#include "natsort.h"
#include "popup.h"
#include "startmenu.h"

#define MAX_APPS 512    /**< most applications of a category */

#define FIXED_COUNT (MENU_RESTART - MENU_RUN + 1)   /**< number of fixed commands */

#define SEARCH_SIZE 32      /**< room for the text of the search */
#define SEARCH_ROWS 10      /**< least height of the search, if the screen has room */
#define SHOWN_MAX   128     /**< rows of the search whose contents are remembered */

#define COMMAND_ITEM(n) (-2 - (n))  /**< a fixed command in sub_app; its own inverse */
#define ROW_OTHER 0x4000            /**< row_code(): no application or command */

/** A window of the menu. */
typedef struct Popup {
    struct Window *win;     /**< the window or NULL */
    MenuView view;          /**< the visible items */
    int hover;              /**< highlighted item or arrow, or ITEM_NONE */
    int offset;             /**< rows above the items: 1 for the text of the search */
} Popup;

static Canvas *canvas;              /**< pens and sizes */
static const AppList *apps;         /**< the applications or NULL */
static BOOL with_icons;             /**< whether the items have icons */
static Popup root;                  /**< recent applications, categories, fixed commands */
static Popup sub;                   /**< the applications of a category, or the search */
static short recent_app[RECENT_MAX];    /**< recent applications in root, places in apps */
static int first;                   /**< their number, and first item of root that is a category */
static int cats[CAT_COUNT];         /**< categories in root, sorted by their labels */
static int ncats;                   /**< their number, 0: root shows a message */
static int fixed;                   /**< first item of root that is a fixed command */
static short sub_app[MAX_APPS];     /**< applications in sub, places in apps, or COMMAND_ITEM() */
static int sub_cat = ITEM_NONE;     /**< item of root that is open in sub */
static BOOL keys_in_sub;            /**< whether the cursor keys move in sub */
static BOOL searching;              /**< whether sub is the search */
static char search_text[SEARCH_SIZE];   /**< what is searched for */
static int search_cursor;           /**< place of the cursor in it */
static BOOL search_changed;         /**< whether the text has changed since the last search */
static int search_rows;             /**< rows of the search without the text */
static int shown[SHOWN_MAX];        /**< what they show, see row_code() */
static int ticks;                   /**< menu_tick() calls until root became active */
static const AppEntry *choice;          /**< the application chosen last */

/**
 * @brief The application of an item.
 * @param p The window.
 * @param item The item.
 * @return Its place in apps, or NO_ICON if it is something else.
 */
static int app_of(const Popup *p, int item)
{
    if (item < 0) return NO_ICON;
    if (p == &sub) return sub_app[item] >= 0 ? sub_app[item] : NO_ICON;
    return item < first ? recent_app[item] : NO_ICON;
}

/**
 * @brief The fixed command of an item.
 * @param p The window.
 * @param item The item.
 * @return Its number, 0 is #MENU_RUN, or -1 if it is something else.
 */
static int command_of(const Popup *p, int item)
{
    if (item < 0) return -1;
    if (p == &sub) return sub_app[item] <= COMMAND_ITEM(0) ? COMMAND_ITEM(sub_app[item]) : -1;
    return item >= fixed ? item - fixed : -1;
}

/**
 * @brief The icon of an item.
 * @param p The window.
 * @param item The item.
 * @return See icons_draw(), or NO_ICON.
 */
static int icon_of(const Popup *p, int item)
{
    if (!with_icons || item < 0) return NO_ICON;
    if (app_of(p, item) != NO_ICON) return app_of(p, item);
    if (command_of(p, item) >= 0) return ICON_MOTIF(MOTIF_RUN + command_of(p, item));
    return ncats ? ICON_MOTIF(MOTIF_UTILITY + cats[item - first]) : NO_ICON;
}

/**
 * @brief The label of an item.
 * @param p The window.
 * @param item The item.
 * @return The label.
 */
static const char *label(const Popup *p, int item)
{
    if (app_of(p, item) != NO_ICON) return apps->entry[app_of(p, item)]->name;
    if (command_of(p, item) >= 0) return S(MSG_MENU_RUN + command_of(p, item));
    if (!ncats) return S(apps ? MSG_NO_APPS : MSG_NO_APPDB);
    return S(MSG_CAT_FIRST + cats[item - first]);
}

/**
 * @brief Height of the rows.
 * @return The height, larger with icons.
 */
static int row_height(void)
{
    return with_icons ? canvas->icon_row_height : canvas->row_height;
}

/**
 * @brief Describe what a row of the search shows, to find those that change.
 * @param row The row, without the text above.
 * @return A number for it.
 */
static int row_code(int row)
{
    int item = menuview_item(&sub.view, row), code = item < 0 ? ROW_OTHER + item : sub_app[item];

    if (!sub.view.count && !row) code = ROW_OTHER;
    return 2 * code + (item != ITEM_NONE && item == sub.hover);
}

/**
 * @brief Draw a row of the search.
 * @param row The row, without the text above.
 */
static void draw_search_row(int row)
{
    int item = menuview_item(&sub.view, row), flags = with_icons ? ROW_ICONS : 0;
    const char *text = "";

    if (item == ITEM_UP) flags |= ROW_UP;
    else if (item == ITEM_DOWN) flags |= ROW_DOWN;
    else if (item != ITEM_NONE) text = label(&sub, item);
    if (item != ITEM_NONE && item == sub.hover) flags |= ROW_ACTIVE;
    if (!sub.view.count && !row) text = S(MSG_SEARCH_NONE);
    draw_popup_row(canvas, sub.win, row + sub.offset, text, icon_of(&sub, item), flags);
    if (row < SHOWN_MAX) shown[row] = row_code(row);
}

/**
 * @brief Draw a row.
 * @param p The window.
 * @param row The row.
 */
static void draw_row(const Popup *p, int row)
{
    int item = menuview_item(&p->view, row), flags = with_icons ? ROW_ICONS : 0;

    if (p == &sub && searching) {
        draw_search_row(row);
        return;
    }
    if (item == ITEM_NONE) return;
    if (item == p->hover) flags |= ROW_ACTIVE;
    if (item == ITEM_UP || item == ITEM_DOWN) {
        flags |= item == ITEM_UP ? ROW_UP : ROW_DOWN;
        draw_popup_row(canvas, p->win, row, "", NO_ICON, flags);
        return;
    }
    if (p == &root && item >= first && item < fixed) flags |= ncats ? ROW_SUBMENU : ROW_DISABLED;
    if (p == &root && item && (item == first || item == fixed)) flags |= ROW_SEPARATOR;
    draw_popup_row(canvas, p->win, row, label(p, item), icon_of(p, item), flags);
}

/**
 * @brief Draw all rows.
 * @param p The window.
 */
static void draw_rows(const Popup *p)
{
    int row;

    for (row = 0; row < p->view.rows; row++) draw_row(p, row);
}

/**
 * @brief Highlight another item.
 * @param p The window.
 * @param item The item, an arrow or ITEM_NONE.
 */
static void set_hover(Popup *p, int item)
{
    int old = p->hover, row;

    if (item == old || !p->win) return;
    p->hover = item;
    if (menuview_show(&p->view, item)) {
        draw_rows(p);
        return;
    }
    for (row = 0; row < p->view.rows; row++) {
        int i = menuview_item(&p->view, row);
        if (i == old || i == item) draw_row(p, row);
    }
}

/**
 * @brief Open a window, as large as its items need.
 * @param p The window.
 * @param count Number of items.
 * @param left Its left edge.
 * @param other Where its right edge goes if there is not enough room on the
 *              right of @p left, but more on this side.
 * @param top Wanted upper edge; moved up if there is not enough room.
 * @param bottom Upper edge of the bar.
 * @param activate Whether it becomes the active window.
 * @return FALSE if it could not be opened.
 */
static BOOL open_popup(Popup *p, int count, int left, int other, int top, int bottom, BOOL activate)
{
    int i, w, width = 0, height, room = canvas->screen->Width - left;

    menuview_init(&p->view, count, (bottom - 2 * canvas->border) / row_height());
    if (p->view.rows < (count < 3 ? count : 3)) return FALSE;
    for (i = 0; i < count; i++) {
        w = draw_popup_width(canvas, label(p, i), EL_MENU, icon_of(p, i) != NO_ICON);
        if (w > width) width = w;
    }
    if (width > room && other > room) {
        if (width > other) width = other;
        left = other - width;
    } else if (width > room) {
        width = room;
    }
    height = p->view.rows * row_height() + 2 * canvas->border;
    if (top > bottom - height) top = bottom - height;

    p->hover = ITEM_NONE;
    p->offset = 0;
    p->win = popup_open(canvas, left, top, width, p->view.rows * row_height(), activate,
                        EL_MENU, NULL);
    if (!p->win) return FALSE;
    draw_rows(p);
    return TRUE;
}

/** @brief Close the submenu, if it is open. */
static void close_sub(void)
{
    if (sub.win) {
        /* a click has made it active: without this the menu would seem to
           have lost the focus and close, see menu_tick() */
        if (IntuitionBase->ActiveWindow == sub.win) {
            ActivateWindow(root.win);
            ticks = 0;
        }
        popup_close(sub.win);
    }
    sub.win = NULL;
    sub.hover = ITEM_NONE;
    sub_cat = ITEM_NONE;
    keys_in_sub = FALSE;
    searching = search_changed = FALSE;
}

/**
 * @brief Open the submenu of a category.
 * @param item The item of root.
 */
static void open_sub(int item)
{
    int row, n;

    if (item == sub_cat) return;
    close_sub();
    if (item < first || item >= first + ncats) return;
    for (row = 0; row < root.view.rows && menuview_item(&root.view, row) != item; row++) ;
    n = startmenu_apps(apps, cats[item - first], sub_app, MAX_APPS);
    if (open_popup(&sub, n, root.win->LeftEdge + root.win->Width - canvas->border,
                   root.win->LeftEdge + canvas->border,
                   root.win->TopEdge + row * row_height(),
                   root.win->TopEdge + root.win->Height, FALSE))
        sub_cat = item;
}

BOOL menu_open(Canvas *c, struct Window *bar, const AppList *list, const Recent *recent, int max,
               BOOL icons)
{
    const char *names[CAT_COUNT];
    int i;

    canvas = c;
    apps = list;
    with_icons = icons;
    for (i = 0; i < CAT_COUNT; i++) names[i] = S(MSG_CAT_FIRST + i);
    ncats = apps ? startmenu_categories(apps, cats) : 0;
    natural_order(names, cats, ncats);
    if (max > RECENT_MAX) max = RECENT_MAX;
    first = apps && recent ? recent_find(recent, apps, recent_app, max) : 0;
    fixed = first + (ncats ? ncats : 1);
    ticks = 0;
    return open_popup(&root, fixed + FIXED_COUNT, bar->LeftEdge, canvas->screen->Width,
                      bar->TopEdge, bar->TopEdge, TRUE);
}

/**
 * @brief Draw the rows of an application.
 * @param p The window.
 * @param app Its place in the list.
 */
static void draw_app(const Popup *p, int app)
{
    int row;

    if (!p->win) return;
    for (row = 0; row < p->view.rows; row++) {
        if (app_of(p, menuview_item(&p->view, row)) == app) draw_row(p, row);
    }
}

void menu_icon(int app)
{
    if (!with_icons) return;
    draw_app(&root, app);
    draw_app(&sub, app);
}

void menu_close(void)
{
    close_sub();
    popup_close(root.win);
    root.win = NULL;
}

BOOL menu_is_open(void)
{
    return root.win != NULL;
}

BOOL menu_owns(const void *id)
{
    return id && (id == root.win || id == sub.win);
}

ULONG menu_signals(void)
{
    return (root.win ? 1UL << root.win->UserPort->mp_SigBit : 0) |
           (sub.win ? 1UL << sub.win->UserPort->mp_SigBit : 0);
}

const AppEntry *menu_choice(void)
{
    return choice;
}

/**
 * @brief Find the item at a position.
 * @param p The window.
 * @param x Horizontal position on the screen.
 * @param y Vertical position on the screen.
 * @param[out] item The item, an arrow or ITEM_NONE.
 * @return FALSE if the position is outside the window.
 */
static BOOL item_at(const Popup *p, int x, int y, int *item)
{
    if (!p->win) return FALSE;
    x -= p->win->LeftEdge;
    y -= p->win->TopEdge;
    if (x < 0 || y < 0 || x >= p->win->Width || y >= p->win->Height) return FALSE;
    *item = y < canvas->border ? ITEM_NONE
                             : menuview_item(&p->view, (y - canvas->border) / row_height() - p->offset);
    return TRUE;
}

/**
 * @brief Carry out a click or Return on an item.
 * @param p The window.
 * @param item The item.
 * @return What to do.
 */
static MenuAction select_item(Popup *p, int item)
{
    if (item < 0) return MENU_NOTHING;
    if (app_of(p, item) != NO_ICON) {
        choice = apps->entry[app_of(p, item)];
        return MENU_LAUNCH;
    }
    if (command_of(p, item) >= 0) return MENU_RUN + command_of(p, item);
    open_sub(item);
    return MENU_NOTHING;
}

MenuAction menu_mouse(int x, int y, BOOL released)
{
    Popup *p = &sub;
    int item;

    if (searching) {
        /* the mouse must not take away what Return would start */
        if (!item_at(p, x, y, &item) || item == ITEM_NONE) return MENU_NOTHING;
        set_hover(p, item);
        return released ? select_item(p, item) : MENU_NOTHING;
    }
    if (!item_at(p, x, y, &item)) {
        set_hover(&sub, ITEM_NONE);
        p = &root;
        if (!item_at(p, x, y, &item)) return MENU_NOTHING;
    }
    keys_in_sub = p == &sub;
    set_hover(p, item);
    if (p == &sub) set_hover(&root, sub_cat);
    return released ? select_item(p, item) : MENU_NOTHING;
}

/**
 * @brief Handle a click with the right button.
 * @param x Horizontal position on the screen.
 * @param y Vertical position on the screen.
 * @return #MENU_CONTEXT if it was on an application.
 */
static MenuAction right_click(int x, int y)
{
    Popup *p = &sub;
    int item;

    menu_mouse(x, y, FALSE);        /* highlight it */
    if (!item_at(p, x, y, &item)) {
        p = &root;
        if (!item_at(p, x, y, &item)) return MENU_NOTHING;
    }
    if (app_of(p, item) == NO_ICON) return MENU_NOTHING;
    choice = apps->entry[app_of(p, item)];
    return MENU_CONTEXT;
}

/** @brief Search again and draw what has changed. */
static void update_search(void)
{
    int n = 0, i;

    search_changed = FALSE;
    if (apps) n = startmenu_search(apps, search_text, sub_app, MAX_APPS - FIXED_COUNT);
    for (i = 0; i < FIXED_COUNT; i++) {
        if (startmenu_rank(search_text, S(MSG_MENU_RUN + i)) != RANK_NONE)
            sub_app[n++] = COMMAND_ITEM(i);
    }
    menuview_init(&sub.view, n, search_rows);
    sub.hover = n ? 0 : ITEM_NONE;

    draw_search_field(canvas, sub.win, search_text, search_cursor, row_height());
    for (i = 0; i < search_rows; i++) {
        if (i >= SHOWN_MAX || shown[i] != row_code(i)) draw_search_row(i);
    }
}

/**
 * @brief Open the search over the menu.
 *
 * It keeps its size while the user types, so it gets the width of the longest
 * name, but at most half of the screen if the menu itself is not wider.
 *
 * @return FALSE if it could not be opened.
 */
static BOOL open_search(void)
{
    int bottom = root.win->TopEdge + root.win->Height, left = root.win->LeftEdge;
    int rows = root.view.rows, most = (bottom - 2 * canvas->border) / row_height();
    int width = 0, limit = canvas->screen->Width / 2, w;
    ULONG i;

    close_sub();
    if (rows < SEARCH_ROWS) rows = SEARCH_ROWS;
    if (rows > most) rows = most;
    if (rows < 4) return FALSE;     /* the text and a view with arrows */
    for (i = 0; apps && i < apps->count && width < limit; i++) {
        if (apps->entry[i]->flags & APPF_NODISPLAY) continue;
        w = draw_popup_width(canvas, apps->entry[i]->name, EL_MENU, with_icons);
        if (w > width) width = w;
    }
    if (width > limit) width = limit;
    if (width > canvas->screen->Width - left) width = canvas->screen->Width - left;
    if (width < root.win->Width) width = root.win->Width;
    sub.win = popup_open(canvas, left, bottom - rows * row_height() - 2 * canvas->border, width,
                         rows * row_height(), FALSE, EL_MENU, root.win);
    if (!sub.win) return FALSE;
    sub.offset = 1;
    search_rows = rows - 1;
    for (i = 0; i < SHOWN_MAX; i++) shown[i] = -1;      /* no row_code() */
    search_text[0] = 0;
    search_cursor = 0;
    searching = keys_in_sub = TRUE;
    return TRUE;
}

/**
 * @brief Insert a typed character at the cursor of the search, which opens if necessary.
 *
 * The search itself follows when no more keys are waiting, see menu_events().
 *
 * @param c The character.
 */
static void type_char(int c)
{
    int n;

    if (!searching && (c == ' ' || !open_search())) return;
    n = strlen(search_text);
    if (n + 1 >= SEARCH_SIZE) return;
    memmove(search_text + search_cursor + 1, search_text + search_cursor, n + 1 - search_cursor);
    search_text[search_cursor++] = c;
    search_changed = TRUE;
}

/**
 * @brief Remove a part of the search; if nothing is left it closes.
 * @param from The first character.
 * @param to The one behind the last.
 */
static void delete_chars(int from, int to)
{
    if (from >= to) return;
    memmove(search_text + from, search_text + to, strlen(search_text + to) + 1);
    search_cursor = from;
    search_changed = TRUE;
    if (!search_text[0]) close_sub();
}

/**
 * @brief Handle the keys that edit the text of the search.
 *
 * With Shift they delete everything on their side of the cursor. String
 * gadgets do that with Backspace and Del, but only move the cursor with the
 * cursor keys; the user wanted it for these as well.
 *
 * @param code The raw key code.
 * @return FALSE if it is another key.
 */
static BOOL edit_key(UWORD code)
{
    int n = strlen(search_text), at = search_cursor;
    BOOL left = code == KEY_LEFT || code == KEY_BACKSPACE;

    if (!left && code != KEY_RIGHT && code != KEY_DEL) return FALSE;
    if (popup_shift()) {
        delete_chars(left ? 0 : at, left ? at : n);
    } else if (code == KEY_BACKSPACE) {
        if (at) delete_chars(at - 1, at);
    } else if (code == KEY_DEL) {
        if (at < n) delete_chars(at, at + 1);
    } else {
        if (left ? at > 0 : at < n) search_cursor += left ? -1 : 1;
        /* else update_search() draws it, together with what was typed */
        if (!search_changed)
            draw_search_field(canvas, sub.win, search_text, search_cursor, row_height());
    }
    return TRUE;
}

/**
 * @brief Handle a key.
 * @param code Its raw key code.
 * @return What to do.
 */
static MenuAction key(UWORD code)
{
    Popup *p = keys_in_sub ? &sub : &root;
    int item;

    if (code & IECODE_UP_PREFIX) return MENU_NOTHING;
    if (popup_char()) {
        type_char(popup_char());
        return MENU_NOTHING;
    }
    if (searching && edit_key(code)) return MENU_NOTHING;
    /* the other keys refer to what was typed before */
    if (search_changed) update_search();
    item = p->hover < 0 ? ITEM_NONE : p->hover;

    switch (code) {
    case KEY_ESC:
        if (!searching) return MENU_CANCEL;
        close_sub();
        break;
    case KEY_UP:
        set_hover(p, item > 0 ? item - 1 : p->view.count - 1);
        break;
    case KEY_DOWN:
        if (p->view.count) set_hover(p, item + 1 < p->view.count ? item + 1 : 0);
        break;
    case KEY_LEFT:
        if (keys_in_sub) {
            set_hover(&sub, ITEM_NONE);
            keys_in_sub = FALSE;
        }
        break;
    case KEY_RIGHT:
    case KEY_RETURN:
    case KEY_ENTER:
        if (keys_in_sub || item >= fixed || app_of(p, item) != NO_ICON)
            return code != KEY_RIGHT ? select_item(p, item) : MENU_NOTHING;
        open_sub(item);
        if (sub.win) {
            keys_in_sub = TRUE;
            set_hover(&sub, 0);
        }
        break;
    }
    return MENU_NOTHING;
}

MenuAction menu_events(void)
{
    MenuAction action = MENU_NOTHING;
    ULONG class;
    UWORD code;
    int x, y;

    /* a message may close the submenu, so the windows are looked up each time */
    while (action == MENU_NOTHING && (popup_message(root.win, &class, &code, &x, &y) ||
                                      popup_message(sub.win, &class, &code, &x, &y))) {
        if (class != IDCMP_RAWKEY && search_changed) update_search();
        if (class == IDCMP_RAWKEY) action = key(code);
        else if (class == IDCMP_MOUSEMOVE) action = menu_mouse(x, y, FALSE);
        else if (class == IDCMP_MOUSEBUTTONS && code == SELECTUP) action = menu_mouse(x, y, TRUE);
        /* not when it goes down: letting it go would already choose in the context menu */
        else if (class == IDCMP_MOUSEBUTTONS && code == MENUUP) action = right_click(x, y);
    }
    /* once for all keys that were waiting: slow computers keep up this way */
    if (search_changed) update_search();
    return action;
}

MenuAction menu_tick(const void *active)
{
    Popup *p = sub.hover == ITEM_UP || sub.hover == ITEM_DOWN ? &sub : &root;

    if (!root.win) return MENU_NOTHING;
    if (menu_owns(active)) ticks = POPUP_ACTIVATE_TICKS;
    else if (ticks >= POPUP_ACTIVATE_TICKS) return MENU_CANCEL;
    else ticks++;

    if (p->win && (p->hover == ITEM_UP || p->hover == ITEM_DOWN)) {
        if (menuview_scroll(&p->view, p->hover)) {
            if (p == &root) close_sub();
            draw_rows(p);
        }
    } else if (root.hover >= 0 && !keys_in_sub && !searching) {
        open_sub(root.hover);
    }
    return MENU_NOTHING;
}
