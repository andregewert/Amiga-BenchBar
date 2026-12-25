/**
 * @file menu.c
 * @brief Windows of the start menu.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <intuition/screens.h>

#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>

#include "draw.h"
#include "locale.h"
#include "menu.h"
#include "startmenu.h"

#define MAX_APPS    512     /**< most applications of a category */
#define ACTIVATE_TICKS 10   /**< how long the menu may take to become active */

/** @name Raw key codes */
/** @{ */
#define KEY_RETURN 0x44     /**< Return */
#define KEY_ESC    0x45     /**< Esc */
#define KEY_UP     0x4C     /**< cursor up */
#define KEY_DOWN   0x4D     /**< cursor down */
#define KEY_RIGHT  0x4E     /**< cursor right */
#define KEY_LEFT   0x4F     /**< cursor left */
/** @} */

/** A window of the menu. */
typedef struct Popup {
    struct Window *win;     /**< the window or NULL */
    MenuView view;          /**< the visible items */
    int hover;              /**< highlighted item or arrow, or ITEM_NONE */
} Popup;

static Canvas *canvas;              /**< pens and sizes */
static const AppList *apps;         /**< the applications or NULL */
static BOOL with_icons;             /**< whether applications have icons */
static Popup root;                  /**< the categories */
static Popup sub;                   /**< the applications of a category */
static int cats[CAT_COUNT];         /**< categories in root */
static int ncats;                   /**< their number, 0: root shows a message */
static short sub_app[MAX_APPS];     /**< applications in sub, places in apps */
static int sub_cat = ITEM_NONE;     /**< item of root that is open in sub */
static BOOL keys_in_sub;            /**< whether the cursor keys move in sub */
static int ticks;                   /**< menu_tick() calls until root became active */
static const char *choice;          /**< the application chosen last */

/**
 * @brief The label of an item.
 * @param p The window.
 * @param item The item.
 * @return The label.
 */
static const char *label(const Popup *p, int item)
{
    if (p == &sub) return apps->entry[sub_app[item]].name;
    if (!ncats) return S(apps ? MSG_NO_APPS : MSG_NO_APPDB);
    return S(MSG_CAT_FIRST + cats[item]);
}

/**
 * @brief Draw a row.
 * @param p The window.
 * @param row The row.
 */
static void draw_row(const Popup *p, int row)
{
    int item = menuview_item(&p->view, row), flags = 0;

    if (item == ITEM_NONE) return;
    if (item == p->hover) flags |= ROW_ACTIVE;
    if (item == ITEM_UP || item == ITEM_DOWN) {
        flags |= item == ITEM_UP ? ROW_UP : ROW_DOWN;
        draw_popup_row(canvas, p->win, row, "", NO_ICON, flags);
        return;
    }
    if (p == &root) flags |= ncats ? ROW_SUBMENU : ROW_DISABLED;
    draw_popup_row(canvas, p->win, row, label(p, item), p == &sub && with_icons ? sub_app[item] : NO_ICON,
                   flags);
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
 * @param top Wanted upper edge; moved up if there is not enough room.
 * @param bottom Upper edge of the bar.
 * @param activate Whether it becomes the active window.
 * @return FALSE if it could not be opened.
 */
static BOOL open_popup(Popup *p, int count, int left, int top, int bottom, BOOL activate)
{
    struct Screen *screen = canvas->screen;
    int i, w, width = 0, height;

    menuview_init(&p->view, count, (bottom - 2 * POPUP_BORDER) / canvas->row_height);
    if (p->view.rows < (count < 3 ? count : 3)) return FALSE;
    for (i = 0; i < count; i++) {
        w = draw_popup_width(canvas, label(p, i), p == &sub && with_icons);
        if (w > width) width = w;
    }
    width += 2 * POPUP_BORDER;
    if (width > screen->Width - left) width = screen->Width - left;
    height = p->view.rows * canvas->row_height + 2 * POPUP_BORDER;
    if (top > bottom - height) top = bottom - height;

    p->hover = ITEM_NONE;
    p->win = OpenWindowTags(NULL,
        WA_CustomScreen, (ULONG)screen,
        WA_Left, left,
        WA_Top, top,
        WA_Width, width,
        WA_Height, height,
        WA_Borderless, TRUE,
        WA_SmartRefresh, TRUE,
        WA_NoCareRefresh, TRUE,
        WA_RMBTrap, TRUE,
        WA_ReportMouse, TRUE,
        WA_Activate, activate,
        WA_IDCMP, IDCMP_MOUSEBUTTONS | IDCMP_MOUSEMOVE | IDCMP_RAWKEY,
        TAG_DONE);
    if (!p->win) return FALSE;
    draw_popup_frame(canvas, p->win);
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
        CloseWindow(sub.win);
    }
    sub.win = NULL;
    sub.hover = ITEM_NONE;
    sub_cat = ITEM_NONE;
    keys_in_sub = FALSE;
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
    if (item < 0 || !ncats) return;
    for (row = 0; row < root.view.rows && menuview_item(&root.view, row) != item; row++) ;
    n = startmenu_apps(apps, cats[item], sub_app, MAX_APPS);
    if (open_popup(&sub, n, root.win->LeftEdge + root.win->Width - POPUP_BORDER,
                   root.win->TopEdge + row * canvas->row_height,
                   root.win->TopEdge + root.win->Height, FALSE))
        sub_cat = item;
}

BOOL menu_open(Canvas *c, struct Window *bar, const AppList *list, BOOL icons)
{
    canvas = c;
    apps = list;
    with_icons = icons;
    ncats = apps ? startmenu_categories(apps, cats) : 0;
    ticks = 0;
    return open_popup(&root, ncats ? ncats : 1, 0, bar->TopEdge, bar->TopEdge, TRUE);
}

void menu_icon(int app)
{
    int row;

    if (!sub.win || !with_icons) return;
    for (row = 0; row < sub.view.rows; row++) {
        int item = menuview_item(&sub.view, row);
        if (item >= 0 && sub_app[item] == app) draw_row(&sub, row);
    }
}

void menu_close(void)
{
    close_sub();
    if (root.win) CloseWindow(root.win);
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

const char *menu_choice(void)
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
    *item = y < POPUP_BORDER ? ITEM_NONE
                             : menuview_item(&p->view, (y - POPUP_BORDER) / canvas->row_height);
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
    if (p == &sub) {
        choice = apps->entry[sub_app[item]].id;
        return MENU_LAUNCH;
    }
    open_sub(item);
    return MENU_NOTHING;
}

MenuAction menu_mouse(int x, int y, BOOL released)
{
    Popup *p = &sub;
    int item;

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
 * @brief Handle a key.
 * @param code Its raw key code.
 * @return What to do.
 */
static MenuAction key(UWORD code)
{
    Popup *p = keys_in_sub ? &sub : &root;
    int item = p->hover < 0 ? ITEM_NONE : p->hover;

    switch (code) {
    case KEY_ESC:
        return MENU_CANCEL;
    case KEY_UP:
        set_hover(p, item > 0 ? item - 1 : p->view.count - 1);
        break;
    case KEY_DOWN:
        set_hover(p, item + 1 < p->view.count ? item + 1 : 0);
        break;
    case KEY_LEFT:
        if (keys_in_sub) {
            set_hover(&sub, ITEM_NONE);
            keys_in_sub = FALSE;
        }
        break;
    case KEY_RIGHT:
    case KEY_RETURN:
        if (keys_in_sub) return code == KEY_RETURN ? select_item(&sub, item) : MENU_NOTHING;
        open_sub(item);
        if (sub.win) {
            keys_in_sub = TRUE;
            set_hover(&sub, 0);
        }
        break;
    }
    return MENU_NOTHING;
}

/**
 * @brief Take a message of a window.
 * @param p The window, may be closed.
 * @param[out] class Its IDCMP class.
 * @param[out] code Its code.
 * @param[out] x Horizontal mouse position on the screen.
 * @param[out] y Vertical mouse position on the screen.
 * @return FALSE if there is none.
 */
static BOOL next_message(const Popup *p, ULONG *class, UWORD *code, int *x, int *y)
{
    struct IntuiMessage *msg;

    if (!p->win || !(msg = (struct IntuiMessage *)GetMsg(p->win->UserPort))) return FALSE;
    *class = msg->Class;
    *code = msg->Code;
    *x = msg->MouseX + p->win->LeftEdge;
    *y = msg->MouseY + p->win->TopEdge;
    ReplyMsg((struct Message *)msg);
    return TRUE;
}

MenuAction menu_events(void)
{
    MenuAction action = MENU_NOTHING;
    ULONG class;
    UWORD code;
    int x, y;

    /* a message may close the submenu, so the windows are looked up each time */
    while (action == MENU_NOTHING && (next_message(&root, &class, &code, &x, &y) ||
                                      next_message(&sub, &class, &code, &x, &y))) {
        if (class == IDCMP_RAWKEY) action = key(code);
        else if (class == IDCMP_MOUSEMOVE) action = menu_mouse(x, y, FALSE);
        else if (class == IDCMP_MOUSEBUTTONS && code == SELECTUP) action = menu_mouse(x, y, TRUE);
    }
    return action;
}

MenuAction menu_tick(const void *active)
{
    Popup *p = sub.hover == ITEM_UP || sub.hover == ITEM_DOWN ? &sub : &root;

    if (!root.win) return MENU_NOTHING;
    if (menu_owns(active)) ticks = ACTIVATE_TICKS;
    else if (ticks >= ACTIVATE_TICKS) return MENU_CANCEL;
    else ticks++;

    if (p->win && (p->hover == ITEM_UP || p->hover == ITEM_DOWN)) {
        if (menuview_scroll(&p->view, p->hover)) {
            if (p == &root) close_sub();
            draw_rows(p);
        }
    } else if (root.hover >= 0 && !keys_in_sub) {
        open_sub(root.hover);
    }
    return MENU_NOTHING;
}
