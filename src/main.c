/**
 * @file main.c
 * @brief BenchBar: start, window of the bar, event loop.
 *
 * The bar is a borderless window at the lower edge of the Workbench screen.
 * Intuition does not report changes of other programs' windows, so the bar
 * looks at them at regular intervals and only draws when something has
 * changed. The interval is a setting (settings.h, or the argument INTERVAL);
 * after a click the bar looks more often for a moment, so that it reacts
 * quickly even with a long interval. Ctrl-C or a second start ends the
 * program; windows it has hidden are shown again.
 *
 * With the setting AutoHide the bar hides its own window with HideWindow()
 * while it is not used, see update_hiding().
 *
 * When the Workbench screen is closed, the bar closes its window and opens
 * it again on the new screen (see wbnotify.h).
 *
 * The start menu shows the applications that AppDb knows (appdb.h). The bar
 * starts AppDb if necessary and keeps the last list when AppDb quits. Icons
 * are read one at a time while there is nothing else to do (icons.h).
 *
 * Windows of the same program can share a button (groups.h, setting GroupWindows).
 * A click on such a button opens the list of its windows (context.h).
 *
 * A click on the clock opens a calendar (calwin.h). A click with the right
 * button opens a context menu (context.h), for a window button or for the
 * start button or the free area of the bar. The buttons beside the start button start the
 * applications that have X-Amiga-QuickLaunch in their desktop file; they can also be
 * among the window buttons, each at the same place as its windows (#QUICK_MERGED). Other
 * programs and ARexx scripts can show symbols beside the clock (server.h, rexx.h). A mouse that rests on
 * something gets a hint (tip.h). The key for the next window shows all windows while its
 * qualifier is held down (switchwin.h, setting Switcher).
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
 */
#include <exec/types.h>
#include <exec/ports.h>
#include <devices/timer.h>
#include <dos/dos.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>

#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/utility.h>

#include <string.h>

#include "appdb.h"
#include "applets.h"
#include "appmatch.h"
#include "benchbar.h"
#include "backdrop.h"
#include "calwin.h"
#include "clock.h"
#include "commodity.h"
#include "context.h"
#include "draw.h"
#include "icons.h"
#include "layout.h"
#include "locale.h"
#include "drops.h"
#include "groups.h"
#include "menu.h"
#include "prefsfile.h"
#include "themefile.h"
#include "recentfile.h"
#include "rexx.h"
#include "server.h"
#include "settings.h"
#include "startmenu.h"
#include "switchwin.h"
#include "system.h"
#include "tip.h"
#include "wbnotify.h"
#include "windows.h"
#include "winlist.h"

#define APPNAME      "BenchBar"             /**< name of the program */
#define VERSION_TEXT "1.0 (29.12.2026)"     /**< version for $VER */

#define INTERVAL_FAST    100    /**< interval after a click (ms) */
#define FAST_LOOKS       5      /**< number of looks at that interval */
#define HIDE_MS          700    /**< how long the unused bar stays before it is hidden */
#define ALERT_MS         5000   /**< the same after a window needs attention */
#define FLASH_MS         400    /**< a button that needs attention changes its colour so often */
#define FLASH_CHANGES    6      /**< number of these changes, then it keeps the colour */
#define OPEN_TRIES       20     /**< attempts to open the bar on a new screen */
#define CLOSE_TRIES      10     /**< looks to wait until a window to be closed is active */
/** The paths of AppDbEditor for start_tool(). */
#define EDITOR "PROGDIR:AppDbEditor", "SYS:Tools/AppDbEditor"

#define APPDB_TRIES      60     /**< attempts to reach AppDb after starting it */

/** Stack of the program (the Workbench may give only 4 KB); datatypes need some. */
unsigned long __stack = 32768;

struct IntuitionBase *IntuitionBase = NULL; /**< V47 for HideWindow() */
struct GfxBase *GfxBase = NULL;             /**< V39 for AllocBitMap() */
extern struct Library *KeymapBase;          /* popup.c */
extern struct Library *DiskfontBase;        /* draw.c */
struct Library *LayersBase = NULL;          /**< V45 for LAYERHIDDEN */

/** Version string for the Version command. */
static const char verstag[] __attribute__((used)) = "$VER: " APPNAME " " VERSION_TEXT;

static Settings chosen;             /**< the user's settings as in the file */
static Settings settings;           /**< the same with the suggestions of the theme */
static AppletList applets;          /**< the applets as last carried out */

/** Icons of the applets when they were started, see icon_changed(). */
static struct {
    char name[APPLET_NAME_SIZE];    /**< name of the applet, "" for a free place */
    struct DateStamp date;          /**< date of its icon, 0 without one */
} applet_icon[APPLET_MAX];
static int applet_restart;          /**< remaining ticks until ended applets are started again, or 0 */
static LONG shell_interval;         /**< argument INTERVAL, 0 if it was not given */

static struct MsgPort port;         /**< public port, finds a running bar */
static BOOL port_added;             /**< whether the port is in the system list */
static struct MsgPort *timer_port;  /**< replies of the timer */
static struct timerequest *timer;   /**< the timer, NULL if not open */
static BOOL timer_running;          /**< whether a request is under way */
static int fast;                    /**< remaining looks at INTERVAL_FAST */
static int tries;                   /**< remaining attempts to open the bar */
static struct Screen *screen;       /**< the Workbench screen, NULL while closed */
static struct Window *win;          /**< the window of the bar, NULL while closed */
static Recent recent;               /**< applications started last */
static int asked_width;                 /**< width asked for last, see fit_bar() */
static int asked_left;                  /**< left edge asked for last */
static ULONG asked_time;                /**< when that was */
static BOOL undrawn;                    /**< whether drawing waits for that */
static BOOL tucked;                 /**< whether the bar is hidden (setting AutoHide) */
static ULONG used;                  /**< when the bar was used last (ms) */
static ULONG stay = HIDE_MS;        /**< how long it stays from then on (ms) */
static BOOL flashing;               /**< whether buttons that need attention flash */
static ULONG flash_start;           /**< since when (ms) */
static BYTE apps_bit = -1;          /**< signal of AppDb */
static const AppList *apps;         /**< the applications or NULL */
static BOOL connected;              /**< whether AppDb tells us about changes */
static int appdb_tries;             /**< remaining attempts to reach AppDb */
static Canvas canvas;               /**< drawing */
static char font[FONT_SIZE];        /**< its font as in the settings */
static Theme theme;                 /**< the look of the settings */
static BOOL restyle;                /**< whether the bar does not have it yet */
static Layout layout;               /**< geometry of the buttons */
static BarState bar;                /**< what the bar shows */
static int held = LAYOUT_NONE;      /**< button on which the mouse button went down */
static const void *held_id;         /**< its window, NULL if it has none */
static int held_app;                /**< its application then */
static const void *pending;         /**< shown again, to be activated once visible */
static BOOL pending_raise;          /**< whether it also comes to the front */
static const void *all_active;      /**< active window when all were hidden, or NULL */
static const void *closing;         /**< to be closed once it is active, or NULL */
static int close_tries;             /**< remaining looks for closing */
static const void *close_id[WINLIST_MAX];   /**< windows to be closed after that one */
static int close_count;             /**< their number */

/** Commands of the context menus. */
typedef enum Command {
    CMD_TOGGLE,     /**< hide or show the window */
    CMD_BACK,       /**< put it behind the others */
    CMD_ZOOM,       /**< switch its size */
    CMD_CLOSE,      /**< click its close gadget */
    CMD_WINDOW,     /**< list of windows: the same as a click on its own button */
    CMD_GROUP_SHOW, /**< show all windows of the button in front of the others */
    CMD_GROUP_HIDE, /**< hide them */
    CMD_GROUP_CLOSE, /**< click their close gadgets */
    CMD_ALL,        /**< hide all windows, or show them again */
    CMD_EDIT,       /**< start AppDbEditor */
    CMD_SETTINGS,   /**< start BenchBarPrefs */
    CMD_QUIT,       /**< end the bar */
    CMD_LAUNCH,     /**< start the application */
    CMD_ENTRY,      /**< edit its entry */
    CMD_LEFT,       /**< quick launch: move it to the left */
    CMD_RIGHT,      /**< quick launch: move it to the right */
    CMD_REMOVE,     /**< quick launch: remove it */
    CMD_SYMBOL,     /**< an item of the menu of a symbol */
    CMD_ADD         /**< start menu: add it to the quick launch area */
} Command;

static struct Window *restart_ask;  /**< requester for restarting, or NULL */
static ContextItem context_item[CONTEXT_MAX];       /**< items of the context menu */
static Command context_command[CONTEXT_MAX];        /**< their commands */
static int context_count;           /**< their number */
static const void *context_id;      /**< the window of the context menu, NULL: something else */
static const void *context_window[WINLIST_MAX];     /**< the windows of a list */
static char context_title[WINLIST_MAX][WINLIST_TITLE];      /**< copies of their titles */
static BOOL context_list;           /**< whether it is the list of the windows of a button */
static const AppEntry *context_app; /**< its application, for app_command() */
static ULONG context_symbol;        /**< number of its symbol, 0: something else */
static SymbolItem symbol_item[SYMBOL_ITEMS];         /**< copy of the menu of that symbol */
static BOOL context_menu;           /**< whether that was clicked in the start menu */

/**
 * @brief Show an error in a requester.
 * @param text Number of the text.
 */
static void error(LONG text)
{
    struct EasyStruct es = { sizeof es, 0, (STRPTR)APPNAME, NULL, (STRPTR)S(MSG_OK) };

    es.es_TextFormat = (STRPTR)S(text);
    if (IntuitionBase) EasyRequestArgs(NULL, &es, NULL, NULL);
}

/**
 * @brief Register the public port, or end a bar that is already running.
 * @return TRUE if this is the only bar.
 */
static BOOL single_instance(void)
{
    struct MsgPort *other;

    port.mp_Node.ln_Type = NT_MSGPORT;
    port.mp_Node.ln_Name = (char *)APPNAME;
    port.mp_Flags = PA_IGNORE;
    port.mp_SigTask = FindTask(NULL);
    Forbid();
    other = FindPort((STRPTR)APPNAME);
    if (other) Signal(other->mp_SigTask, SIGBREAKF_CTRL_C);
    else {
        AddPort(&port);
        port_added = TRUE;
    }
    Permit();
    return port_added;
}

/** @brief Collect the applications for the quick launch buttons. */
static void set_quick(void)
{
    /* the button that is held down may become another one */
    if (held <= LAYOUT_QUICK || (held >= 0 && !held_id)) held = bar.pressed = LAYOUT_NONE;
    bar.merged = settings.quick == QUICK_MERGED;
    bar.quick_count = settings.quick && apps ? startmenu_quick(apps, bar.quick, QUICK_MAX) : 0;
    canvas.pressed_count = -1;
}

/** @brief Read the settings file; if that is not possible, all stays as it is. */
static void read_settings(void)
{
    prefsfile_read(&chosen);
    if (themefile_read(chosen.theme, &theme)) restyle = TRUE;
    settings = chosen;
    settings_merge(&settings, &theme.suggested);
    if (shell_interval) settings.interval = shell_interval;
    /* who switches the list off does not want it to be kept, either */
    if (!settings.recent && recent.count) {
        recent.count = 0;
        recentfile_write(&recent);
    }
    bar.content = settings.button_content;
    bar.programs = settings.program_icons;
    set_quick();
    commodity_hotkeys(settings.menu_key, settings.window_key);
}

/** @brief Stop the timer. */
static void stop_timer(void)
{
    if (timer_running) {
        AbortIO((struct IORequest *)timer);
        WaitIO((struct IORequest *)timer);
        timer_running = FALSE;
    }
}

/** @brief Start the timer (again) for the next look at the windows. */
static void start_timer(void)
{
    LONG ms = settings.interval;

    /* a hidden bar has to notice soon that the mouse touches the edge */
    if (fast > 0 || menu_is_open() || context_is_open() || switchwin_is_open() || tucked || flashing) {
        if (fast > 0) fast--;
        if (ms > INTERVAL_FAST) ms = INTERVAL_FAST;
    }
    stop_timer();
    timer->tr_node.io_Command = TR_ADDREQUEST;
    timer->tr_time.tv_secs = ms / 1000;
    timer->tr_time.tv_micro = ms % 1000 * 1000;
    SendIO((struct IORequest *)timer);
    timer_running = TRUE;
}

/**
 * @brief Read the arguments of a start from the Shell.
 * @return TRUE if they are valid (else the reason was printed).
 */
static BOOL read_args(void)
{
    LONG *args[1] = { NULL };
    struct RDArgs *rda = ReadArgs((STRPTR)"INTERVAL/K/N", (LONG *)args, NULL);

    if (!rda) {
        PrintFault(IoErr(), (STRPTR)APPNAME);
        return FALSE;
    }
    if (args[0]) shell_interval = settings_interval(*args[0]);
    FreeArgs(rda);
    return TRUE;
}

/**
 * @brief Compute the geometry of the bar.
 * @param c Its canvas.
 * @param[out] l The geometry.
 * @param width Width of the bar.
 * @param widest Width that it may grow to, see layout_compute().
 * @param g The window buttons.
 * @return The width that is really needed.
 */
static int arrange(Canvas *c, Layout *l, int width, int widest, const Groups *g)
{
    unsigned char narrow[BUTTONS_MAX];
    int k;

    for (k = 0; k < g->count; k++) narrow[k] = !g->size[k];
    return layout_compute(l, width, widest, c->height, theme.bar_margin, theme.bar_spacing,
                          draw_start_width(c, settings.button_content),
                          draw_button_width(c, settings.button_width, settings.button_content),
                          settings.clock ? draw_clock_width(c, clock_text()) : 0,
                          theme.symbol_size + TRAY_SPACE, settings.symbols ? server_tray()->count : 0,
                          bar.merged ? 0 : bar.quick_count, g->count, narrow,
                          draw_button_width(c, 0, CONTENT_ICONS));
}

/**
 * @brief Compute width and place of the bar from the settings.
 *
 * It is as wide as its content, or has a fixed width with at least room for the
 * start button, the clock and some more buttons.
 *
 * @param c Its canvas.
 * @param[out] left Its left edge.
 * @return Its width.
 */
static int place_bar(Canvas *c, int *left)
{
    static Layout l;    /* large */
    int least;

    if (settings.bar_width == BAR_WIDTH_AUTO) {
        least = arrange(c, &l, c->screen->Width, c->screen->Width, &bar.groups);
    } else {
        least = draw_start_width(c, settings.button_content) + 6 * c->height;
        if (settings.clock) least += draw_clock_width(c, clock_text());
    }
    return layout_place(c->screen->Width, settings.bar_width, settings.bar_position, least, left);
}

/**
 * @brief Open the window of the bar.
 * @param c Its canvas, gets the width of the bar.
 * @return The window or NULL.
 */
static struct Window *open_window(Canvas *c)
{
    int left;

    if (settings.clock) clock_update(settings.clock_date);
    c->width = asked_width = place_bar(c, &left);
    asked_left = left;
    undrawn = FALSE;
    return OpenWindowTags(NULL,
        WA_PubScreen, (ULONG)c->screen,
        WA_Left, left,
        WA_Top, c->screen->Height - c->height,
        WA_Width, c->width,
        WA_Height, c->height,
        WA_Borderless, TRUE,
        WA_SmartRefresh, TRUE,
        WA_NoCareRefresh, TRUE,
        WA_RMBTrap, TRUE,
        WA_ReportMouse, TRUE,
        WA_IDCMP, IDCMP_MOUSEBUTTONS | IDCMP_MOUSEMOVE | IDCMP_INACTIVEWINDOW | IDCMP_CHANGEWINDOW,
        WA_MinWidth, 1,
        WA_MaxWidth, ~0,
        TAG_DONE);
}

/**
 * @brief Open the bar on the Workbench screen.
 * @return 0 on success, else the number of the message with the reason.
 */
static LONG open_bar(void)
{
    static WinEntry snap[WINLIST_MAX];
    const void *active;
    int menus;

    /* the lock is released once the window keeps the screen open */
    if (!(screen = LockPubScreen((STRPTR)"Workbench"))) return MSG_ERR_SCREEN;
    /* its width may depend on them */
    set_quick();
    winlist_update(&bar.windows, snap, windows_snapshot(screen, NULL, snap, WINLIST_MAX, &active, &menus));
    if (draw_init(&canvas, screen, settings.font, &theme)) win = open_window(&canvas);
    if (!win) draw_exit(&canvas);
    UnlockPubScreen(NULL, screen);
    if (!win) {
        screen = NULL;
        return MSG_ERR_WINDOW;
    }
    strcpy(font, settings.font);
    restyle = FALSE;
    icons_sizes(theme.bar_icon, theme.menu_icon);
    icons_screen(screen);
    server_size(theme.symbol_size);
    server_reload();
    bar.pressed = LAYOUT_NONE;
    tucked = FALSE;
    used = system_milliseconds();
    return 0;
}

/**
 * @brief Test whether the settings ask for another font, look, width or place.
 * @return TRUE if the bar needs a new window.
 */
static BOOL needs_window(void)
{
    int left, width;

    if (restyle || strcmp(font, settings.font)) return TRUE;
    if (settings.clock) clock_update(settings.clock_date);
    width = place_bar(&canvas, &left);
    return width != win->Width || left != win->LeftEdge;
}

/**
 * @brief Open the bar again with font, look, width and place of the settings.
 *
 * It gets a new window. The menus have to be closed. The old window stays if
 * that fails; hidden windows stay hidden.
 */
static void renew_bar(void)
{
    static Canvas c;    /* large */
    struct Window *fresh = NULL;

    strcpy(font, settings.font);
    restyle = FALSE;
    if (draw_init(&c, screen, font, &theme)) fresh = open_window(&c);
    if (!fresh) {
        draw_exit(&c);
        return;
    }
    tip_close();
    commodity_watch(NULL);
    drops_detach(FALSE);
    CloseWindow(win);
    draw_exit(&canvas);
    canvas = c;
    icons_sizes(theme.bar_icon, theme.menu_icon);
    server_size(theme.symbol_size);
    win = fresh;
    held = bar.pressed = LAYOUT_NONE;
    tucked = FALSE;
    used = system_milliseconds();
}

/**
 * @brief Show the hidden windows again and close the bar.
 *
 * Hidden windows must not stay behind: nobody could show them any more, and
 * they would silently keep the screen from closing.
 */
static void close_bar(void)
{
    int i;

    if (!win) return;
    commodity_watch(NULL);
    menu_close();
    context_close();
    calwin_close();
    switchwin_close();
    commodity_hold(FALSE);
    tip_close();
    backdrop_exit();
    if (restart_ask) FreeSysRequest(restart_ask);
    restart_ask = NULL;
    for (i = 0; i < bar.windows.count; i++) {
        if (bar.windows.entry[i].ours) windows_show(screen, bar.windows.entry[i].id);
    }
    icons_screen(NULL);     /* gives back the pens of the screen */
    drops_detach(FALSE);
    draw_exit(&canvas);
    CloseWindow(win);
    win = NULL;
    screen = NULL;
    memset(&bar, 0, sizeof bar);
    bar.content = settings.button_content;
    bar.programs = settings.program_icons;
    held = LAYOUT_NONE;
    pending = NULL;
    closing = NULL;
    close_count = 0;
    all_active = NULL;
}

static LONG attention(const void *window, BOOL on);
static LONG program_attention(const char *name, BOOL on);
static void end_applets(const AppletList *wanted);

/**
 * @brief Open libraries, timer, notifications and the bar.
 * @return TRUE on success (else a requester was shown).
 */
static BOOL setup(void)
{
    LONG problem;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 47);
    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 39);
    LayersBase = OpenLibrary((STRPTR)"layers.library", 45);
    KeymapBase = OpenLibrary((STRPTR)"keymap.library", 37);
    DiskfontBase = OpenLibrary((STRPTR)"diskfont.library", 36);
    if (!IntuitionBase || !GfxBase || !LayersBase) {
        if (!IntuitionBase)
            IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 36);
        error(MSG_ERR_VERSION);
        return FALSE;
    }

    timer_port = CreateMsgPort();
    timer = (struct timerequest *)CreateIORequest(timer_port, sizeof *timer);
    if (timer && OpenDevice((STRPTR)TIMERNAME, UNIT_VBLANK, (struct IORequest *)timer, 0)) {
        DeleteIORequest((struct IORequest *)timer);
        timer = NULL;
    }
    if (!timer) {
        error(MSG_ERR_TIMER);
        return FALSE;
    }

    settings_defaults(&chosen);   /* in case the file cannot be read now */
    commodity_open(APPNAME, APPNAME " " VERSION_TEXT, S(MSG_CX_DESCR));
    recentfile_read(&recent);
    server_open(attention);
    rexx_open(program_attention);
    prefsfile_open();               /* first watch, then read: no change is missed */
    themefile_open();
    theme_parse("", &theme);        /* in case the file cannot be read now */
    read_settings();
    apps_bit = AllocSignal(-1);
    wbnotify_init();
    drops_open();
    if ((problem = open_bar())) {
        error(problem);
        return FALSE;
    }
    return TRUE;
}

/** @brief Close everything setup() and single_instance() opened. */
static void cleanup(void)
{
    drops_detach(TRUE);
    close_bar();
    drops_exit();
    rexx_close();
    end_applets(NULL);
    server_close();
    icons_exit();
    prefsfile_close();
    themefile_close();
    commodity_close();
    system_exit();
    wbnotify_exit();
    if (connected) appdb_unsubscribe();
    appdb_release(apps);
    if (apps_bit != -1) FreeSignal(apps_bit);
    if (timer) {
        stop_timer();
        CloseDevice((struct IORequest *)timer);
        DeleteIORequest((struct IORequest *)timer);
    }
    if (timer_port) DeleteMsgPort(timer_port);
    if (DiskfontBase) CloseLibrary(DiskfontBase);
    if (KeymapBase) CloseLibrary(KeymapBase);
    if (LayersBase) CloseLibrary(LayersBase);
    if (GfxBase) CloseLibrary((struct Library *)GfxBase);
    if (IntuitionBase) CloseLibrary((struct Library *)IntuitionBase);
    if (port_added) RemPort(&port);
}

static void update(BOOL force);
static void start_prefs(void);
static void open_app_context(const AppEntry *app);
static void open_list(int k);
static void close_next(void);

/**
 * @brief Test whether a bar as wide as its content needs another size now.
 *
 * It stays as it is while something hangs on it or a button is held.
 *
 * @param[out] width The size it needs.
 * @param[out] left Its left edge then.
 * @return TRUE if it does.
 */
static BOOL misfit(int *width, int *left)
{
    if (settings.bar_width != BAR_WIDTH_AUTO || tucked || held != LAYOUT_NONE || menu_is_open() ||
        context_is_open() || calwin_is_open() || switchwin_is_open())
        return FALSE;
    *width = place_bar(&canvas, left);
    return *width != win->Width || *left != win->LeftEdge;
}

/**
 * @brief Give a bar as wide as its content the right size.
 *
 * Intuition changes the window with the next input event, in the task of
 * input.device, and sends IDCMP_CHANGEWINDOW then. That task must not have to wait
 * for the layers: while the Workbench drags icons it holds them and needs the
 * input. So nothing is asked for as long as they are locked.
 *
 * @return TRUE if the window is about to change, so it is not worth drawing.
 */
static BOOL fit_bar(void)
{
    int width, left;

    if (!misfit(&width, &left)) return FALSE;
    if (width == asked_width && left == asked_left) {
        /* should Intuition not do it, the bar is drawn as it is */
        return undrawn && system_milliseconds() - asked_time < 500;
    }
    if (!AttemptSemaphore(&screen->LayerInfo.Lock)) return FALSE;
    ReleaseSemaphore(&screen->LayerInfo.Lock);
    tip_close();
    asked_width = width;
    asked_left = left;
    asked_time = system_milliseconds();
    ChangeWindowBox(win, left, win->TopEdge, width, win->Height);
    return TRUE;
}

/**
 * @brief Find out which windows share a button now.
 *
 * To be called after everything that has an influence on it, before anything is
 * done with the number of a button.
 *
 * @return TRUE if the buttons are other ones.
 */
static BOOL regroup(void)
{
    static Layout l;    /* large */
    static Groups g;
    BOOL on = settings.group == GROUP_ALWAYS, changed;
    int width = settings.bar_width == BAR_WIDTH_AUTO ? screen->Width : win->Width;
    int quick = bar.merged ? bar.quick_count : 0, k;

    groups_build(&g, &bar.windows, on, bar.quick, quick, ICON_MOTIF(MOTIF_WINDOW));
    if (settings.group == GROUP_FULL) {
        arrange(&canvas, &l, width, width, &g);
        if (l.squeezed) groups_build(&g, &bar.windows, on = TRUE, bar.quick, quick, ICON_MOTIF(MOTIF_WINDOW));
    }
    /* windows are more important than applications that are not running */
    while (quick > 0) {
        arrange(&canvas, &l, width, width, &g);
        if (l.count == g.count) break;
        groups_build(&g, &bar.windows, on, bar.quick, --quick, ICON_MOTIF(MOTIF_WINDOW));
    }
    changed = groups_collect(&g, &bar.windows) || g.windows != bar.groups.windows ||
              g.count != bar.groups.count || g.fixed != bar.groups.fixed ||
              memcmp(g.of, bar.groups.of, g.windows * sizeof *g.of) ||
              memcmp(g.app, bar.groups.app, g.count * sizeof *g.app);
    bar.groups = g;

    /* the buttons may have moved under the mouse */
    if (held >= 0 && (k = held_id ? groups_find(&g, &bar.windows, held_id) : groups_empty(&g, held_app)) != held) {
        if (k < 0) k = LAYOUT_NONE;
        if (bar.pressed == held) bar.pressed = k;
        held = k;
        changed = TRUE;
    }
    return changed;
}

/**
 * @brief The text for the button of several windows.
 * @param k The button.
 * @return The name of their program as far as it is known, else the title of the first one.
 */
static const char *group_name(int k)
{
    const WinEntry *e = &bar.windows.entry[bar.groups.first[k]];
    const char *file = icons_program_file(e->picture);

    if (apps && e->app >= 0) return apps->entry[e->app]->name;
    if (e->picture == ICON_MOTIF(MOTIF_OTHER)) return S(MSG_GROUP_DRAWERS);
    return file ? appmatch_file(file) : e->title;
}

/**
 * @brief The text for a button.
 * @param k The button.
 * @return The title of its window or the name of its program.
 */
static const char *button_label(int k)
{
    if (!bar.groups.size[k]) return apps->entry[bar.groups.app[k]]->name;
    return bar.groups.size[k] > 1 ? group_name(k) : bar.windows.entry[bar.groups.first[k]].title;
}

/**
 * @brief Find out what is at a position of the bar.
 * @param x Horizontal position.
 * @param y Vertical position.
 * @return See layout_hit(). While the bar changes its size, the picture may still
 *         have buttons that do not exist any more; they are nothing.
 */
static int bar_hit(int x, int y)
{
    int hit = layout_hit(&layout, x, y);

    return hit >= bar.groups.count ? LAYOUT_NONE : hit;
}

/** @brief Tell the Workbench where icons can be dropped now. */
static void update_drops(void)
{
    int count;
    const Box *targets = draw_targets(&layout, &bar, &count);

    drops_update(win, &layout, targets, count);
}

/** @brief Compute the geometry and draw the bar. */
static void redraw(void)
{
    int k;

    regroup();
    switchwin_update();
    for (k = 0; k < bar.groups.count; k++) bar.label[k] = button_label(k);
    if ((undrawn = fit_bar())) return;
    canvas.width = win->Width;
    bar.tray = server_tray();
    if (settings.clock) bar.clock = clock_text();
    arrange(&canvas, &layout, canvas.width,
            settings.bar_width == BAR_WIDTH_AUTO ? screen->Width : canvas.width, &bar.groups);
    draw_bar(&canvas, win, &layout, &bar);
    if (drops_signal()) {
        drops_pictures(NULL, NULL);
        draw_pressed(&canvas, &layout, &bar);
        drops_pictures(canvas.bitmap, canvas.pressed);
    }
    update_drops();
}

/**
 * @brief Close the start menu, the context menu, the calendar or the window switcher.
 * @param refocus Give the window that was active before the focus back.
 */
static void close_menu(BOOL refocus)
{
    commodity_hold(FALSE);
    if (!menu_is_open() && !context_is_open() && !calwin_is_open() && !switchwin_is_open()) return;
    menu_close();
    context_close();
    calwin_close();
    switchwin_close();
    bar.menu = FALSE;
    if (refocus) windows_focus(screen, bar.current);
    redraw();
}

/**
 * @brief Get the current list of AppDb.
 *
 * If AppDb has quit, the old list stays.
 */
static void get_apps(void)
{
    const AppList *list = apps_bit != -1 ? appdb_get(1UL << apps_bit) : NULL;
    int i;

    connected = list != NULL;
    if (!list) return;
    appdb_tries = 0;
    close_menu(TRUE);       /* it shows the old list */
    icons_apps(list);
    appdb_release(apps);
    apps = list;
    for (i = 0; i < bar.windows.count; i++) bar.windows.entry[i].app = WIN_APP_UNKNOWN;
    set_quick();
    if (win) update(TRUE);
}

/** @brief Connect to AppDb; start it if it is not running. */
static void connect_appdb(void)
{
    get_apps();
    if (!connected && !appdb_tries && appdb_start()) appdb_tries = APPDB_TRIES;
}

/** @brief Show the bar if it is hidden, and keep it for a moment. */
static void show_bar(void)
{
    used = system_milliseconds();
    stay = HIDE_MS;
    if (!tucked) return;
    /* its content may have changed: a new window has the right size at once */
    if (settings.bar_width == BAR_WIDTH_AUTO && needs_window()) {
        renew_bar();
        redraw();
        if (!tucked) return;
    }
    windows_show(screen, win);
    tucked = FALSE;
}

/** @brief Show the symbols after they have changed. */
static void symbols_changed(void)
{
    /* there may be another one under the mouse now */
    if (LAYOUT_IS_TRAY(held)) held = bar.pressed = LAYOUT_NONE;
    if (context_is_open() && context_symbol && tray_find(server_tray(), context_symbol) < 0)
        close_menu(TRUE);
    if (win) redraw();
}

/** @brief Open the start menu. */
static void open_menu(void)
{
    tip_close();
    show_bar();
    if (!connected) connect_appdb();
    if (!menu_open(&canvas, win, apps, settings.recent ? &recent : NULL, settings.recent_count,
                   settings.menu_icons)) return;
    bar.menu = TRUE;
    redraw();
    start_timer();
}

/**
 * @brief Ask whether the computer shall be restarted.
 *
 * The bar goes on working meanwhile; handle_restart() takes the answer.
 */
static void ask_restart(void)
{
    struct EasyStruct es = { sizeof es, 0, (STRPTR)APPNAME, NULL, NULL };

    if (restart_ask) {
        WindowToFront(restart_ask);
        ActivateWindow(restart_ask);
        return;
    }
    es.es_TextFormat = (STRPTR)S(MSG_RESTART);
    es.es_GadgetFormat = (STRPTR)S(MSG_RESTART_GADGETS);
    restart_ask = BuildEasyRequestArgs(win, &es, 0, NULL);
    /* 0 and 1: no window, the answer of an alert; do not restart then */
    if (restart_ask == NULL || restart_ask == (struct Window *)1) {
        restart_ask = NULL;
        DisplayBeep(screen);
    }
}

/** @brief Look for the answer to ask_restart(). */
static void handle_restart(void)
{
    LONG answer = SysReqHandler(restart_ask, NULL, FALSE);

    if (answer == -2) return;
    FreeSysRequest(restart_ask);
    restart_ask = NULL;
    if (answer == 1) system_restart();
}

/**
 * @brief Start an application.
 * @param app The application.
 * @param drop Icons with files for it, or NULL.
 * @param remember Whether it is recently used from now on; not if it is always
 *                 one click away.
 */
static void launch(const AppEntry *app, const IconDrop *drop, BOOL remember)
{
    LONG result = drop ? appdb_open(app->id, drop->file, drop->count) : appdb_launch(app->id);

    if (result != APPDB_OK) DisplayBeep(screen);
    else if (remember && settings.recent && recent_add(&recent, app->id)) recentfile_write(&recent);
}

/**
 * @brief Carry out what the user has chosen in the start menu.
 * @param action The choice.
 */
static void menu_action(MenuAction action)
{
    if (action == MENU_LAUNCH) {
        const AppEntry *app = menu_choice();    /* in the list, not in the menu */

        close_menu(FALSE);
        launch(app, NULL, TRUE);
    } else if (action == MENU_CONTEXT) {
        open_app_context(menu_choice());
    } else if (action != MENU_NOTHING) {
        close_menu(TRUE);
        if (action == MENU_RUN && !system_execute()) DisplayBeep(screen);
        if (action == MENU_SETTINGS) start_prefs();
        if (action == MENU_RESTART) ask_restart();
    }
}

/**
 * @brief Compare a window title with an AmigaDOS pattern, without case.
 * @param pattern The pattern.
 * @param title The title.
 * @return Non-zero if it matches.
 */
static int match_title(const char *pattern, const char *title)
{
    static UBYTE parsed[2 * 256 + 2];

    return strlen(pattern) < 256 &&
           ParsePatternNoCase((STRPTR)pattern, parsed, sizeof parsed) >= 0 &&
           MatchPatternNoCase(parsed, (STRPTR)title);
}

/**
 * @brief Test whether the mouse is between the left and right end of the bar.
 * @return TRUE if it is, at any height.
 */
static BOOL at_bar(void)
{
    return screen->MouseX >= win->LeftEdge && screen->MouseX < win->LeftEdge + win->Width;
}

/**
 * @brief Test whether the mouse touches the lower edge of our screen below the bar.
 *
 * A bar that does not always stay in front comes there this way.
 *
 * @return TRUE if it does and the screen is the front one.
 */
static BOOL at_edge(void)
{
    return IntuitionBase->FirstScreen == screen && screen->MouseY >= screen->Height - 1 && at_bar();
}

/**
 * @brief Hide the bar while it is not used, or show it again.
 *
 * It is in use while the mouse is over it, a mouse button is held down on it
 * or one of its menus is open. A hidden window can still be drawn into, so
 * nothing else has to know about it.
 */
static void update_hiding(void)
{
    if (!settings.auto_hide || at_edge() || held != LAYOUT_NONE || menu_is_open() ||
        context_is_open() || calwin_is_open() ||
        (!tucked && IntuitionBase->FirstScreen == screen && screen->MouseY >= win->TopEdge &&
         at_bar())) {
        show_bar();
    } else if (!tucked && system_milliseconds() - used >= stay) {
        tip_close();
        /* else the keyboard would belong to nobody */
        if (IntuitionBase->ActiveWindow == win) windows_focus(screen, bar.current);
        windows_hide(screen, win);
        tucked = TRUE;
    }
}

/**
 * @brief Let the buttons that need attention flash, and end that for the active window.
 * @return TRUE if the bar has to be drawn.
 */
static BOOL update_flash(void)
{
    int i = winlist_find(&bar.windows, bar.current);
    BOOL old = bar.flash, changed = FALSE;

    bar.flash = TRUE;
    if (flashing) {
        ULONG changes = (system_milliseconds() - flash_start) / FLASH_MS;

        if (changes >= FLASH_CHANGES) flashing = FALSE;
        else bar.flash = !(changes & 1);
    }
    if (i >= 0 && bar.windows.entry[i].urgent && !bar.windows.entry[i].hidden) {
        bar.windows.entry[i].urgent = 0;
        changed = TRUE;
    }
    return changed || bar.flash != old;
}

/**
 * @brief Find the applications of new windows and of windows with a new title.
 *
 * A window that belongs to nobody yet is looked at again the next time.
 *
 * @return TRUE if a button has to be drawn with another icon.
 */
static BOOL find_apps(void)
{
    char program[64];
    const void *owner;
    BOOL found = FALSE;
    int i;

    for (i = 0; i < bar.windows.count; i++) {
        WinEntry *e = &bar.windows.entry[i];

        if (e->app != WIN_APP_UNKNOWN) continue;
        owner = windows_program(screen, e->id, program, sizeof program);
        e->app = appmatch_find(apps, program, e->title, match_title);
        if (e->app >= 0) found = TRUE;
        else if (!owner) e->app = WIN_APP_UNKNOWN;
        e->owner = owner;
        /* its drawers have a size gadget, its requesters do not */
        if (!e->picture && !strcmp(program, "Workbench") &&
            (windows_abilities(screen, e->id) & WINDOW_CAN_SIZE)) {
            e->picture = ICON_MOTIF(MOTIF_OTHER);
            found = TRUE;
        }
    }
    return found;
}

/**
 * @brief Test whether the files of programs that AppDb does not know are needed.
 * @return TRUE if they are, for their icons or to find windows that belong together.
 */
static BOOL needs_programs(void)
{
    return settings.group != GROUP_NEVER ||
           (settings.program_icons && settings.button_content != CONTENT_TEXT);
}

/**
 * @brief Find a window whose program has to be looked for.
 * @return Its place or -1.
 */
static int nameless_window(void)
{
    int i;

    /* AppDb comes first, if it is about to start */
    if (!needs_programs() || (!apps && appdb_tries > 0)) return -1;
    for (i = 0; i < bar.windows.count; i++) {
        if (bar.windows.entry[i].app == WIN_APP_NONE && !bar.windows.entry[i].picture) return i;
    }
    return -1;
}

/**
 * @brief Look for the program of a window; its icon is read later.
 * @param i Place of the window.
 */
static void find_program(int i)
{
    WinEntry *e = &bar.windows.entry[i];
    char file[256];

    if (windows_program_file(screen, e->id, file, sizeof file)) e->picture = icons_program(file);
    if (!e->picture) e->picture = ICON_MOTIF(MOTIF_WINDOW);
    if (regroup()) redraw();
    else switchwin_update();
}

/** @brief Forget the icons of programs that have no window any more. */
static void clean_programs(void)
{
    int used[WINLIST_MAX], i;

    for (i = 0; i < bar.windows.count; i++) used[i] = bar.windows.entry[i].picture;
    icons_programs_used(used, i);
}

/**
 * @brief Look at the windows and draw the bar if something has changed.
 *
 * A click on the bar activates its own window. The window that was active
 * before stays marked, else a second click could not hide it.
 *
 * @param force Draw in any case.
 */
static void update(BOOL force)
{
    static WinEntry snap[WINLIST_MAX];
    const void *active;
    int menus, width, left, i;
    BOOL covered;
    int count = windows_snapshot(screen, win, snap, WINLIST_MAX, &active, &menus);

    if (winlist_update(&bar.windows, snap, count)) {
        force = TRUE;
        clean_programs();
    }
    if (settings.clock && clock_update(settings.clock_date)) force = TRUE;
    if (find_apps()) force = TRUE;
    if (regroup()) force = TRUE;
    if (active != win && !menu_owns(active) && !context_owns(active) &&
        !calwin_owns(active) && !switchwin_owns(active) && !tip_owns(active) &&
        active != bar.current) {
        bar.current = active;
        force = TRUE;
    }

    if (update_flash()) force = TRUE;

    if (pending) {
        i = winlist_find(&bar.windows, pending);
        if (i < 0) pending = NULL;
        else if (!bar.windows.entry[i].hidden) {
            if (pending_raise) windows_activate(screen, pending);
            else windows_focus(screen, pending);
            pending = NULL;
        }
    }
    if (closing) {
        i = winlist_find(&bar.windows, closing);
        if (i < 0 || close_tries-- <= 0 ||
            (!bar.windows.entry[i].hidden && windows_close(screen, closing) == CLOSE_DONE))
            closing = NULL;
    }
    if (!closing && close_count) close_next();
    if (undrawn || (misfit(&width, &left) && (width != asked_width || left != asked_left))) force = TRUE;
    if (force) redraw();

    if (!menus) update_hiding();
    if (tucked) {
        commodity_watch(NULL);
        return;
    }

    /* stay in front or come there, but do not disturb menus */
    covered = windows_covered(screen, win->WLayer, NULL);
    if (covered && !menus && (settings.on_top || at_edge())) {
        WindowToFront(win);
        covered = FALSE;
    }
    commodity_watch(covered ? NULL : win);
}

/** @brief Give up what was still to be done with windows: the user wants something else. */
static void forget(void)
{
    pending = NULL;
    closing = NULL;
    close_count = 0;
}

/**
 * @brief Show a hidden window and activate it when it is visible.
 * @param id The window.
 */
static void show_window(const void *id)
{
    windows_show(screen, id);
    pending = id;
    pending_raise = TRUE;
}

/**
 * @brief Hide a window; it is shown again at the latest when the bar ends.
 * @param e The window.
 */
static void hide_window(WinEntry *e)
{
    e->ours = 1;
    e->together = 0;
    windows_hide(screen, e->id);
    if (e->id == bar.current) bar.current = NULL;
}

/**
 * @brief Test whether a window is visible.
 * @return TRUE if there is one, so that toggle_all() can hide it.
 */
static BOOL any_visible(void)
{
    int i;

    for (i = 0; i < bar.windows.count; i++) {
        if (!bar.windows.entry[i].hidden) return TRUE;
    }
    return FALSE;
}

/**
 * @brief Hide all windows, or show those again that were hidden this way.
 *
 * Windows that were hidden one by one before stay hidden. The old order and
 * the active window come back.
 */
static void toggle_all(void)
{
    int depth[WINLIST_MAX], i = winlist_together(&bar.windows);

    forget();
    if (i >= 0) {
        do {
            WinEntry *e = &bar.windows.entry[i];

            windows_show(screen, e->id);
            e->together = 0;
            /* the active one, else the one in front, which is the last */
            if (pending != all_active || !pending) pending = e->id;
        } while ((i = winlist_together(&bar.windows)) >= 0);
        pending_raise = FALSE;
        all_active = NULL;
        return;
    }
    all_active = bar.current;
    /* first all depths: hiding may change them */
    for (i = 0; i < bar.windows.count; i++)
        depth[i] = windows_depth(screen, bar.windows.entry[i].layer);
    for (i = 0; i < bar.windows.count; i++) {
        WinEntry *e = &bar.windows.entry[i];

        if (e->hidden) continue;
        hide_window(e);
        e->together = 1 + depth[i];
    }
}

/** @brief Look at the windows more often for a moment. */
static void look_soon(void)
{
    fast = FAST_LOOKS;
    start_timer();
}

/**
 * @brief Bring a window to the front and activate it.
 * @param e The window.
 */
static void bring(const WinEntry *e)
{
    look_soon();
    forget();
    if (e->hidden) show_window(e->id);
    else windows_activate(screen, e->id);
}

/**
 * @brief React to a click on a window button, or on a window in a list.
 *
 * A hidden window is shown, a window in the background comes to the front,
 * and the active window is hidden if nothing covers it.
 *
 * @param e The window.
 */
static void toggle_window(WinEntry *e)
{
    if (e->hidden || e->id != bar.current || windows_covered(screen, e->layer, win->WLayer)) {
        bring(e);
    } else {
        look_soon();
        forget();
        hide_window(e);
    }
}

/**
 * @brief React to a click on a button.
 *
 * For several windows their list opens, without any the application starts.
 *
 * @param k The button.
 */
static void clicked(int k)
{
    if (!bar.groups.size[k]) launch(apps->entry[bar.groups.app[k]], NULL, FALSE);
    else if (bar.groups.size[k] > 1) open_list(k);
    else toggle_window(&bar.windows.entry[bar.groups.first[k]]);
}

/** @brief Open the calendar above the clock. */
static void open_calendar(void)
{
    if (calwin_open(&canvas, win)) start_timer();
    else DisplayBeep(screen);
}

static void open_context(int x, int hit);

/**
 * @brief Pass on that a symbol was clicked, or open its menu if it wants that.
 * @param i Place of the symbol.
 */
static void click_symbol(int i)
{
    const Symbol *symbol = server_tray()->symbol[i];
    Box box = layout.tray[i];

    if (symbol->click_menu && symbol->item_count) {
        open_context(box.x, LAYOUT_TRAY - i);
        return;
    }
    /* as high as the bar, so that a window can be placed beside it */
    box.x += win->LeftEdge;
    box.y = win->TopEdge;
    box.h = win->Height;
    if (!server_click(i, &box)) DisplayBeep(screen);
}

/**
 * @brief Handle a message of the window.
 * @param class Its IDCMP class.
 * @param code Its code.
 * @param x Horizontal mouse position.
 * @param y Vertical mouse position.
 */
static void handle(ULONG class, UWORD code, int x, int y)
{
    int hit = bar_hit(x, y), pressed = bar.pressed;

    /* the mouse was pressed on the start button and dragged into the menu */
    if (held == LAYOUT_START && menu_is_open() &&
        (class == IDCMP_MOUSEMOVE || class == IDCMP_MOUSEBUTTONS)) {
        BOOL released = class == IDCMP_MOUSEBUTTONS && code == SELECTUP;

        if (released) held = LAYOUT_NONE;
        if (code != SELECTDOWN || class == IDCMP_MOUSEMOVE) {
            menu_action(menu_mouse(x + win->LeftEdge, y + win->TopEdge, released));
            return;
        }
    }

    if (class == IDCMP_MOUSEBUTTONS && code == SELECTDOWN) {
        BOOL was_open = menu_is_open(), had_calendar = calwin_is_open();
        BOOL had_list = context_is_open() && context_list;
        ULONG had_symbol = context_is_open() ? context_symbol : 0;

        if (!settings.on_top) WindowToFront(win);   /* may be partly covered */
        tip_close();

        close_menu(hit == LAYOUT_START || hit == LAYOUT_CLOCK);
        if (hit == LAYOUT_START) {
            held = LAYOUT_NONE;
            if (!was_open) {
                open_menu();
                held = LAYOUT_START;
            }
            return;
        }
        /* a second click on the clock only closes the calendar */
        if (hit == LAYOUT_CLOCK && had_calendar) hit = LAYOUT_NONE;
        /* the buttons may be other ones now; the same with the list of windows */
        if (hit >= 0) hit = bar_hit(x, y);
        if (hit >= 0 && had_list && groups_find(&bar.groups, &bar.windows, context_id) == hit)
            hit = LAYOUT_NONE;
        /* and with the menu of a symbol that opens with a click */
        if (had_symbol && LAYOUT_IS_TRAY(hit)) {
            const Symbol *symbol = server_tray()->symbol[LAYOUT_TRAY - hit];

            if (symbol->number == had_symbol && symbol->click_menu) hit = LAYOUT_NONE;
        }
        held = pressed = hit;
        held_id = hit >= 0 && bar.groups.size[hit] ? bar.windows.entry[bar.groups.first[hit]].id : NULL;
        held_app = hit >= 0 ? bar.groups.app[hit] : -1;
    } else if (class == IDCMP_MOUSEBUTTONS && code == SELECTUP) {
        pressed = LAYOUT_NONE;
        if (hit == held && hit >= 0) clicked(hit);
        if (hit == held && hit == LAYOUT_CLOCK) open_calendar();
        if (hit == held && LAYOUT_IS_TRAY(hit)) click_symbol(LAYOUT_TRAY - hit);
        if (hit == held && hit <= LAYOUT_QUICK)
            launch(apps->entry[bar.quick[LAYOUT_QUICK - hit]], NULL, FALSE);
        held = LAYOUT_NONE;
    } else if (class == IDCMP_INACTIVEWINDOW) {
        held = pressed = LAYOUT_NONE;
    } else if (class == IDCMP_MOUSEMOVE && held != LAYOUT_NONE) {
        pressed = hit == held ? held : LAYOUT_NONE;
    }
    if (pressed != bar.pressed) {
        bar.pressed = pressed;
        redraw();
    }
}

/**
 * @brief Handle icons that were dropped on the bar.
 *
 * On a button of an application for quick launch, also with windows, they are opened
 * with it. On another window button only the window comes to the front, or the list of windows opens, so they
 * can be dropped there.
 */
static void handle_drops(void)
{
    IconDrop *drop;

    while ((drop = drops_get())) {
        int hit = bar_hit(drop->x, drop->y);

        if (hit <= LAYOUT_QUICK) {
            launch(apps->entry[bar.quick[LAYOUT_QUICK - hit]], drop, FALSE);
        } else if (hit >= 0 && bar.groups.app[hit] >= 0) {
            launch(apps->entry[bar.groups.app[hit]], drop, FALSE);
        } else if (hit >= 0) {
            if (bar.groups.size[hit] > 1) open_list(hit);
            else bring(&bar.windows.entry[bar.groups.first[hit]]);
        }
        FreeVec(drop);
    }
}

/** @brief Try to open the bar after the Workbench screen was opened. */
static void try_open(void)
{
    tries--;
    if (!open_bar()) {
        tries = 0;
        update(TRUE);
    }
}

/** @brief Handle all waiting notifications about the Workbench screen. */
static void handle_notify(void)
{
    WbEvent event;

    /* the order of closing, opening and replying matters, see wbnotify.h */
    while ((event = wbnotify_get()) != WBN_NONE) {
        if (event == WBN_CLOSE) {
            close_bar();
            tries = 0;
        } else if (event == WBN_OPEN && !win) {
            tries = OPEN_TRIES;
        }
        wbnotify_reply();
    }
    if (!win && tries > 0) {
        try_open();
        start_timer();
    }
}

/** @brief Show or close the hint for what is under the mouse. */
static void update_tip(void)
{
    static const char clock_id;     /* only its address counts */
    const void *target = NULL;
    const char *text = "";
    int hit, x = 0;

    if (tip_owns(IntuitionBase->ActiveWindow)) {    /* the user has clicked on it */
        tip_close();
        windows_focus(screen, bar.current);
        return;
    }
    if (settings.hints && held == LAYOUT_NONE && !menu_is_open() && !context_is_open() &&
        !calwin_is_open() && !switchwin_is_open() && windows_under_mouse(screen, win)) {
        hit = bar_hit(screen->MouseX - win->LeftEdge, screen->MouseY - win->TopEdge);
        if (hit >= 0) {
            if (bar.groups.size[hit]) target = bar.windows.entry[bar.groups.first[hit]].id;
            else target = apps->entry[bar.groups.app[hit]];
            text = button_label(hit);
            x = layout.button[hit].x;
        } else if (hit <= LAYOUT_QUICK) {
            target = apps->entry[bar.quick[LAYOUT_QUICK - hit]];
            text = ((const AppEntry *)target)->name;
            x = layout.quick[LAYOUT_QUICK - hit].x;
        } else if (LAYOUT_IS_TRAY(hit)) {
            const Symbol *symbol = server_tray()->symbol[LAYOUT_TRAY - hit];

            target = symbol;
            text = symbol->hint;
            x = layout.tray[LAYOUT_TRAY - hit].x;
        } else if (hit == LAYOUT_CLOCK) {
            target = &clock_id;
            text = clock_long_date();
            x = layout.clock.x;
        }
    }
    tip_tick(&canvas, win, target, text, x);
}

static void switch_tick(void);
static void update_applets(void);

/** @brief Regular work of the timer. */
static void tick(void)
{
    backdrop_tick();
    windows_cleanup();
    if (server_check()) symbols_changed();
    if (win) update_drops();    /* the Workbench may have started after us */
    if (!system_poll()) DisplayBeep(screen);
    if (applet_restart && !--applet_restart) update_applets();
    if (appdb_tries > 0) {
        appdb_tries--;
        if (appdb_running()) get_apps();
    }
    if (win) {
        update(FALSE);
        /* bar.current is up to date now, for the focus */
        if (!context_is_open()) menu_action(menu_tick(IntuitionBase->ActiveWindow));
        if (context_tick(IntuitionBase->ActiveWindow) == CONTEXT_CANCEL ||
            (context_is_open() && context_id && winlist_find(&bar.windows, context_id) < 0))
            close_menu(TRUE);
        if (!calwin_tick(IntuitionBase->ActiveWindow)) close_menu(TRUE);
        switch_tick();
        update_tip();
    } else if (tries > 0) {
        try_open();
    }
}

/**
 * @brief Start one of the programs that belong to the bar.
 *
 * If it is already open, it comes to the front by itself.
 *
 * @param own Its path in the drawer of the bar.
 * @param installed Its path after the installation.
 * @param args Its arguments, at most 250 characters.
 * @return FALSE if it could not be started.
 */
static BOOL run_tool(const char *own, const char *installed, const char *args)
{
    const char *names[2];
    char command[512];
    BPTR lock;
    int i;

    names[0] = own;
    names[1] = installed;
    for (i = 0; i < 2; i++) {
        BOOL ok;

        if (!(lock = Lock((STRPTR)names[i], ACCESS_READ))) continue;
        /* PROGDIR: means another drawer in the new Shell, so use the full path */
        command[0] = '"';
        ok = NameFromLock(lock, (STRPTR)command + 1, sizeof command - 254);
        UnLock(lock);
        if (!ok) continue;
        strcat(command, "\" ");
        strcat(command, args);
        if (system_command(command)) return TRUE;
    }
    return FALSE;
}

/**
 * @brief The same as run_tool(), with a flash of the screen if it fails.
 * @param own See there.
 * @param installed See there.
 * @param args See there.
 */
static void start_tool(const char *own, const char *installed, const char *args)
{
    if (!run_tool(own, installed, args)) DisplayBeep(screen);
}

/**
 * @brief End the applets that the bar shall not start any more.
 *
 * They end because their symbol is removed, see api/benchbar.h.
 *
 * @param wanted The new list, NULL to end all that are switched on.
 */
static void end_applets(const AppletList *wanted)
{
    int i, k;

    for (i = 0; i < applets.count; i++) {
        const Applet *a = &applets.applet[i];

        if (!a->on) continue;
        k = wanted ? applets_find(wanted, a->name) : -1;
        if (k >= 0 && wanted->applet[k].on) continue;
        if ((k = tray_applet(server_tray(), a->name)) >= 0) server_remove(k);
    }
}

/**
 * @brief Test whether the icon of an applet is another one than at the last call.
 *
 * An applet reads its tooltypes only when it starts.
 *
 * @param name The applet.
 * @return FALSE also at the first call.
 */
static BOOL icon_changed(const char *name)
{
    static const char *const drawers[] = { APPLETS_OWN, APPLETS_DRAWER };
    static struct FileInfoBlock fib __attribute__((aligned(4)));
    struct DateStamp date = { 0, 0, 0 };
    char path[sizeof APPLETS_OWN + sizeof APPLETS_DRAWER + APPLET_NAME_SIZE + 5];
    BOOL changed;
    int i;

    for (i = 0; i < 2; i++) {
        BPTR lock;

        strcpy(path, drawers[i]);
        strcat(path, name);
        if (!(lock = Lock((STRPTR)path, ACCESS_READ))) continue;
        UnLock(lock);
        strcat(path, ".info");
        if ((lock = Lock((STRPTR)path, ACCESS_READ))) {
            if (Examine(lock, &fib)) date = fib.fib_Date;
            UnLock(lock);
        }
        break;
    }
    for (i = 0; i < APPLET_MAX && *applet_icon[i].name && !applets_same(applet_icon[i].name, name); i++) ;
    if (i == APPLET_MAX) {
        /* full of applets that are gone: begin again */
        memset(applet_icon, 0, sizeof applet_icon);
        i = 0;
    }
    changed = *applet_icon[i].name && memcmp(&date, &applet_icon[i].date, sizeof date);
    strcpy(applet_icon[i].name, name);
    applet_icon[i].date = date;
    return changed;
}

/**
 * @brief Carry out the setting for the applets: end, start and sort them.
 *
 * One whose icon has changed is ended and started again a moment later, so
 * that it reads its tooltypes and the old one has finished before.
 *
 * Also starts those that the user has ended meanwhile. One that is just
 * starting has no symbol yet and may be started twice; the second one finds
 * the symbol of the first and ends.
 */
static void update_applets(void)
{
    AppletList wanted;
    int i, k;

    applets_read(settings.applets, &wanted);
    end_applets(&wanted);
    applets = wanted;
    server_order(&applets);
    symbols_changed();
    /* without symbols they would be of no use */
    for (i = 0; settings.symbols && i < applets.count; i++) {
        const Applet *a = &applets.applet[i];
        char own[sizeof APPLETS_OWN + APPLET_NAME_SIZE];
        char installed[sizeof APPLETS_DRAWER + APPLET_NAME_SIZE];

        if (!a->on) continue;
        if ((k = tray_applet(server_tray(), a->name)) >= 0) {
            /* without the bar there is no timer that would start it again */
            if (!win || !icon_changed(a->name)) continue;
            server_remove(k);
            symbols_changed();
            applet_restart = 3;
            continue;
        }
        icon_changed(a->name);
        strcpy(own, APPLETS_OWN);
        strcat(own, a->name);
        strcpy(installed, APPLETS_DRAWER);
        strcat(installed, a->name);
        /* no complaint about one that is missing: this happens at every start */
        run_tool(own, installed, "");
    }
}

/** @brief Open the settings. */
static void start_prefs(void)
{
    start_tool("PROGDIR:BenchBarPrefs", "SYS:Prefs/BenchBarPrefs", "");
}

/**
 * @brief Add an item to the context menu that is being made.
 * @param text Number of its label.
 * @param command Its command.
 * @param enabled Whether it can be chosen.
 */
static void add_item(LONG text, Command command, BOOL enabled)
{
    context_item[context_count].text = text;
    context_item[context_count].label = NULL;
    context_item[context_count].enabled = enabled;
    context_item[context_count].mark = 0;
    context_command[context_count++] = command;
}

/**
 * @brief Open the context menu with the items that were added.
 * @param x Its left edge on the screen.
 * @param top Its upper edge.
 */
static void show_context(int x, int top)
{
    context_close();    /* a second click may come before the menu is active */
    if (context_open(&canvas, win, x, top, context_item, context_count)) start_timer();
    else DisplayBeep(screen);
}

/**
 * @brief Open the list of the windows of a button.
 * @param k The button.
 */
static void open_list(int k)
{
    int i, first = bar.groups.first[k];

    tip_close();
    context_count = 0;
    context_id = bar.windows.entry[first].id;
    context_list = TRUE;
    context_app = NULL;
    context_symbol = 0;
    context_menu = FALSE;
    for (i = 0; i < bar.groups.size[k]; i++) {
        const WinEntry *e = &bar.windows.entry[first + i];

        add_item(0, CMD_WINDOW, TRUE);
        /* the window may be closed or get another title while the list is open */
        strcpy(context_title[i], e->title);
        context_window[i] = e->id;
        context_item[i].label = context_title[i];
        context_item[i].mark = ROW_WINDOW | (e->hidden ? ROW_HIDDEN : e->id == bar.current ? ROW_CURRENT : 0) |
                               (e->urgent ? ROW_ALERT : 0);
    }
    show_context(win->LeftEdge + layout.button[k].x, win->TopEdge);
}

/**
 * @brief Add the items for the windows of a button to the context menu.
 * @param k The button.
 */
static void add_group_items(int k)
{
    BOOL visible = FALSE, can_close = FALSE;
    int i;

    for (i = 0; i < bar.groups.size[k]; i++) {
        const WinEntry *e = &bar.windows.entry[bar.groups.first[k] + i];

        if (!e->hidden) visible = TRUE;
        if (windows_abilities(screen, e->id) & WINDOW_CAN_CLOSE) can_close = TRUE;
    }
    add_item(MSG_GROUP_SHOW, CMD_GROUP_SHOW, TRUE);
    add_item(MSG_GROUP_HIDE, CMD_GROUP_HIDE, visible);
    add_item(MSG_GROUP_CLOSE, CMD_GROUP_CLOSE, can_close);
}

/**
 * @brief Add the items for an application for quick launch to the context menu.
 * @param app The application.
 * @param running Whether it has windows; the items follow those for them.
 */
static void add_quick_items(const AppEntry *app, BOOL running)
{
    context_app = app;
    add_item(running ? MSG_CTX_AGAIN : MSG_CTX_START, CMD_LAUNCH, TRUE);
    if (running) context_item[context_count - 1].mark = ROW_SEPARATOR;
    add_item(MSG_CTX_ENTRY, CMD_ENTRY, TRUE);
    add_item(MSG_CTX_LEFT, CMD_LEFT, app->quick > 1);
    add_item(MSG_CTX_RIGHT, CMD_RIGHT, app->quick < (ULONG)bar.quick_count);
    add_item(MSG_CTX_REMOVE, CMD_REMOVE, TRUE);
}

/**
 * @brief Open the context menu of the bar.
 * @param x Position of the mouse in the bar.
 * @param hit Its button (see layout_hit()): a window, a quick launch button, a
 *            symbol with a menu, everything else means the bar.
 */
static void open_context(int x, int hit)
{
    const Symbol *symbol = LAYOUT_IS_TRAY(hit) ? server_tray()->symbol[LAYOUT_TRAY - hit] : NULL;
    int i;

    tip_close();
    context_count = 0;
    context_id = NULL;
    context_list = FALSE;
    context_app = NULL;
    context_symbol = 0;
    context_menu = FALSE;
    if (hit >= 0 && bar.groups.size[hit] > 1) {
        context_id = bar.windows.entry[bar.groups.first[hit]].id;
        add_group_items(hit);
        x = layout.button[hit].x;
    } else if (hit >= 0 && bar.groups.size[hit]) {
        const WinEntry *e = &bar.windows.entry[bar.groups.first[hit]];
        int can = windows_abilities(screen, e->id);

        context_id = e->id;
        add_item(e->hidden ? MSG_CTX_SHOW : MSG_CTX_HIDE, CMD_TOGGLE, TRUE);
        add_item(MSG_CTX_BACK, CMD_BACK, !e->hidden);
        add_item(MSG_CTX_ZOOM, CMD_ZOOM, !e->hidden && (can & WINDOW_CAN_ZOOM));
        add_item(MSG_CTX_CLOSE, CMD_CLOSE, (can & WINDOW_CAN_CLOSE) != 0);
        x = layout.button[hit].x;
    } else if (hit >= 0) {
        x = layout.button[hit].x;
    } else if (hit <= LAYOUT_QUICK) {
        i = LAYOUT_QUICK - hit;
        add_quick_items(apps->entry[bar.quick[i]], FALSE);
        x = layout.quick[i].x;
    } else if (symbol && symbol->item_count) {
        /* a copy: the program may change its menu while this one is open */
        context_symbol = symbol->number;
        memcpy(symbol_item, symbol->item, sizeof symbol_item);
        for (i = 0; i < symbol->item_count; i++) {
            add_item(0, CMD_SYMBOL, !symbol_item[i].disabled);
            context_item[i].label = symbol_item[i].label;
            if (symbol_item[i].line) context_item[i].mark = ROW_SEPARATOR;
        }
        x = layout.tray[LAYOUT_TRAY - hit].x;
    } else {
        BOOL again = winlist_together(&bar.windows) >= 0;

        add_item(again ? MSG_CTX_SHOW_ALL : MSG_CTX_HIDE_ALL, CMD_ALL, again || any_visible());
        add_item(MSG_CTX_EDIT_MENU, CMD_EDIT, TRUE);
        add_item(MSG_CTX_SETTINGS, CMD_SETTINGS, TRUE);
        add_item(MSG_CTX_QUIT, CMD_QUIT, TRUE);
        /* the start button has this menu, too: a bar may have no free area */
        if (hit == LAYOUT_START) x = layout.start.x;
    }
    if (hit >= 0 && bar.groups.app[hit] >= 0)
        add_quick_items(apps->entry[bar.groups.app[hit]], bar.groups.size[hit] > 0);
    show_context(win->LeftEdge + x, win->TopEdge);
}

/**
 * @brief Open the context menu of an application in the start menu.
 *
 * The start menu stays open below it; both close together.
 *
 * @param app The application.
 */
static void open_app_context(const AppEntry *app)
{
    context_count = 0;
    context_id = NULL;
    context_list = FALSE;
    context_app = app;
    context_symbol = 0;
    context_menu = TRUE;
    add_item(MSG_CTX_START, CMD_LAUNCH, TRUE);
    add_item(MSG_CTX_ENTRY, CMD_ENTRY, TRUE);
    if (app->quick) add_item(MSG_CTX_REMOVE, CMD_REMOVE, TRUE);
    else add_item(MSG_CTX_ADD, CMD_ADD, settings.quick != 0);
    show_context(screen->MouseX, screen->MouseY);
}

/**
 * @brief Close a window; if necessary update() goes on with it.
 * @param e The window.
 */
static void close_window(const WinEntry *e)
{
    if (windows_close(screen, e->id) == CLOSE_DONE) return;
    /* a Shell window has to be active */
    closing = e->id;
    close_tries = CLOSE_TRIES;
    if (e->hidden) show_window(e->id);
    else windows_focus(screen, e->id);
}

/**
 * @brief Close the next one of several windows.
 *
 * One with each look at the windows: the first may end the program, or open a
 * requester that blocks the others.
 */
static void close_next(void)
{
    const void *id = close_id[0];
    int i = winlist_find(&bar.windows, id);

    memmove(close_id, close_id + 1, --close_count * sizeof *close_id);
    if (i >= 0 && (windows_abilities(screen, id) & WINDOW_CAN_CLOSE)) close_window(&bar.windows.entry[i]);
    /* the next one soon */
    if (close_count && fast < FAST_LOOKS) fast = FAST_LOOKS;
}

/**
 * @brief Carry out a command for the windows of a button.
 * @param command The command.
 * @param k The button.
 */
static void group_command(Command command, int k)
{
    WinEntry *e = &bar.windows.entry[bar.groups.first[k]];
    const void *last = NULL;
    int i, n = bar.groups.size[k];

    forget();
    for (i = 0; i < n; i++, e++) {
        if (command == CMD_GROUP_SHOW) {
            if (e->hidden) windows_show(screen, e->id);
            else windows_raise(screen, e->id);
            /* the active one stays that */
            if (!last || last != bar.current) last = e->id;
        } else if (command == CMD_GROUP_HIDE) {
            if (!e->hidden) hide_window(e);
        } else if (command == CMD_GROUP_CLOSE) {
            close_id[close_count++] = e->id;
        }
    }
    if (last) {
        pending = last;
        pending_raise = TRUE;
    }
    if (close_count) close_next();
}

/**
 * @brief Carry out a command for a window.
 * @param command The command.
 * @param index Its place.
 */
static void window_command(Command command, int index)
{
    WinEntry *e = &bar.windows.entry[index];

    forget();
    switch (command) {
    case CMD_TOGGLE:
        if (e->hidden) show_window(e->id);
        else hide_window(e);
        break;
    case CMD_BACK:
        windows_back(screen, e->id);
        break;
    case CMD_ZOOM:
        windows_zoom(screen, e->id);
        break;
    case CMD_CLOSE:
        close_window(e);
        break;
    default:
        break;
    }
}

/**
 * @brief Open an entry of the start menu in AppDbEditor.
 * @param id AppEntry.id of the application.
 */
static void edit_entry(const char *id)
{
    char args[250] = "ENTRY \"", *d = args + strlen(args);

    /* '*' is the escape character of AmigaDOS inside quotes */
    for (; *id && d < args + sizeof args - 4; id++) {
        if (*id == '"' || *id == '*') *d++ = '*';
        *d++ = *id;
    }
    strcpy(d, "\"");
    start_tool(EDITOR, args);
}

/**
 * @brief Carry out a command for an application.
 * @param command The command.
 * @param app The application.
 * @return FALSE if it is another command.
 */
static BOOL app_command(Command command, const AppEntry *app)
{
    LONG result = APPDB_OK;

    switch (command) {
    case CMD_LAUNCH: launch(app, NULL, context_menu); break;
    case CMD_ENTRY: edit_entry(app->id); break;
    case CMD_LEFT: result = appdb_quick(app->id, app->quick - 1); break;
    case CMD_RIGHT: result = appdb_quick(app->id, app->quick + 1); break;
    case CMD_REMOVE: result = appdb_quick(app->id, 0); break;
    case CMD_ADD: result = appdb_quick(app->id, ~0UL); break;     /* at the end */
    default: return FALSE;
    }
    if (result != APPDB_OK) DisplayBeep(screen);
    return TRUE;
}

/**
 * @brief Carry out what the user has chosen in the context menu.
 * @param chosen Result of context_events().
 */
static void context_action(int chosen)
{
    Command command;
    int i;

    if (chosen == CONTEXT_NOTHING) return;
    if (chosen == CONTEXT_CANCEL) {
        close_menu(TRUE);
        return;
    }
    command = context_command[chosen];
    close_menu(command != CMD_LAUNCH);
    if (context_app && app_command(command, context_app)) return;
    if (command == CMD_SYMBOL) {
        server_menu(context_symbol, symbol_item[chosen].id);
    } else if (command == CMD_ALL) {
        toggle_all();
        look_soon();
    } else if (command == CMD_EDIT) {
        start_tool(EDITOR, "");
    } else if (command == CMD_SETTINGS) {
        start_prefs();
    } else if (command == CMD_QUIT) {
        Signal(FindTask(NULL), SIGBREAKF_CTRL_C);
    } else if (command == CMD_WINDOW) {
        if ((i = winlist_find(&bar.windows, context_window[chosen])) >= 0) toggle_window(&bar.windows.entry[i]);
    } else if (command == CMD_GROUP_SHOW || command == CMD_GROUP_HIDE || command == CMD_GROUP_CLOSE) {
        if ((i = groups_find(&bar.groups, &bar.windows, context_id)) >= 0) group_command(command, i);
        look_soon();
    } else if ((i = winlist_find(&bar.windows, context_id)) >= 0) {
        window_command(command, i);
        look_soon();
    }
}

/** @brief Open the start menu with its key, or close it. */
static void toggle_menu(void)
{
    BOOL was_open = menu_is_open();

    close_menu(TRUE);
    if (was_open) return;
    if (IntuitionBase->FirstScreen != screen) ScreenToFront(screen);
    if (!settings.on_top) WindowToFront(win);
    open_menu();
}

/**
 * @brief Activate the next window with its key.
 *
 * Hidden windows are left out: going through all windows would show them all.
 * If another screen is in front, only the bar's screen comes back.
 *
 * @param step 1 for the next one, -1 for the previous one.
 */
static void next_window(int step)
{
    BOOL away = IntuitionBase->FirstScreen != screen;
    int i;

    tip_close();
    close_menu(FALSE);
    update(FALSE);      /* the user may just have activated another window */
    if (away) ScreenToFront(screen);
    i = winlist_find(&bar.windows, bar.current);
    if (!away || i < 0 || bar.windows.entry[i].hidden)
        i = winlist_next(&bar.windows, bar.current, step);
    if (i < 0) return;
    forget();
    windows_activate(screen, bar.windows.entry[i].id);
    look_soon();
}

/** @brief Activate the window chosen with the key, and close the switcher. */
static void switch_now(void)
{
    const void *id = switchwin_chosen();
    int i;

    /* the focus goes back only if there is no other window to get it */
    close_menu(winlist_find(&bar.windows, id) < 0);
    if ((i = winlist_find(&bar.windows, id)) >= 0) bring(&bar.windows.entry[i]);
}

/**
 * @brief Handle the key for the next window.
 *
 * With the setting Switcher all windows are shown until the qualifier is released,
 * hidden ones, too; without it the next window becomes active at once. Both do not
 * depend on how long the key is pressed.
 *
 * @param step 1 for the next one, -1 for the previous one.
 */
static void window_key(int step)
{
    int i;

    if (switchwin_is_open()) {
        switchwin_step(step);
        return;
    }
    if (settings.switcher && IntuitionBase->FirstScreen == screen) {
        tip_close();
        close_menu(FALSE);
        commodity_hold(TRUE);
        /* without a qualifier nothing would close it again */
        if (commodity_held()) {
            forget();
            update(FALSE);      /* the user may just have activated another window */
            i = winlist_next(&bar.windows, bar.current, step);
            if (switchwin_open(&canvas, &bar, i < 0 ? NULL : bar.windows.entry[i].id)) {
                start_timer();
                return;
            }
        }
        commodity_hold(FALSE);
    }
    next_window(step);
}

/** @brief Regular work for the switcher: notice that it is not wanted any more. */
static void switch_tick(void)
{
    if (!switchwin_is_open()) return;
    /* also if the release of the key was not seen */
    if (!commodity_held()) switch_now();
    else if (!switchwin_tick(IntuitionBase->ActiveWindow)) close_menu(TRUE);
}

/**
 * @brief Handle the waiting events of the commodity.
 * @return FALSE if the program shall end.
 */
static BOOL handle_commodity(void)
{
    CxEvent event;
    int x, y, hit;

    while ((event = commodity_next(&x, &y)) != CXE_NONE) {
        if (event == CXE_QUIT) return FALSE;
        if (!win) continue;
        if (event == CXE_MENU) {
            /* with the usual keys this is Esc while the qualifier is held down */
            if (switchwin_is_open()) close_menu(TRUE);
            else toggle_menu();
            continue;
        }
        if (event == CXE_NEXT || event == CXE_PREVIOUS) {
            window_key(event == CXE_NEXT ? 1 : -1);
            continue;
        }
        if (event == CXE_RELEASED) {
            if (switchwin_is_open() && !commodity_held()) switch_now();
            continue;
        }
        close_menu(TRUE);
        hit = bar_hit(x, y);
        /* the way out if a program does not react any more */
        if (event == CXE_SHIFT_RIGHT && LAYOUT_IS_TRAY(hit)) {
            tip_close();
            server_remove(LAYOUT_TRAY - hit);
            symbols_changed();
            continue;
        }
        open_context(x, hit);
    }
    return TRUE;
}

/**
 * @brief Highlight the button of a window, or end that; see server_open().
 * @param window The window.
 * @param on Whether it needs attention.
 * @return enum BarResult.
 */
static LONG attention(const void *window, BOOL on)
{
    WinEntry *e;
    int i;

    if (!win) return BAR_NOTFOUND;
    update(FALSE);      /* the window may be new or have become active */
    if ((i = winlist_find(&bar.windows, window)) < 0) return BAR_NOTFOUND;
    e = &bar.windows.entry[i];
    if (!on) {
        e->urgent = 0;
        redraw();
    } else if (settings.attention && !e->urgent && (e->hidden || e->id != bar.current)) {
        e->urgent = 1;
        bar.flash = flashing = TRUE;
        flash_start = system_milliseconds();
        show_bar();
        stay = ALERT_MS;
        redraw();
        start_timer();
    }
    return BAR_OK;
}

/**
 * @brief Highlight the buttons of all windows of a program, or end that; see
 *        rexx_open().
 * @param name The application's desktop file, its name, or its program file.
 * @param on Whether they need attention.
 * @return enum BarResult.
 */
static LONG program_attention(const char *name, BOOL on)
{
    const void *found[WINLIST_MAX];
    LONG result = BAR_NOTFOUND;
    char program[64];
    int count = 0, i;

    if (!win) return BAR_NOTFOUND;
    update(FALSE);      /* there may be new windows */
    for (i = 0; i < bar.windows.count; i++) {
        const WinEntry *e = &bar.windows.entry[i];
        const AppEntry *app = apps && e->app >= 0 ? apps->entry[e->app] : NULL;

        windows_program(screen, e->id, program, sizeof program);
        if (!Stricmp((STRPTR)program, (STRPTR)name) ||
            (app && (!Stricmp((STRPTR)app->id, (STRPTR)name) ||
                     !Stricmp((STRPTR)app->name, (STRPTR)name))))
            found[count++] = e->id;
    }
    /* each call may change the list */
    for (i = 0; i < count; i++) {
        if (attention(found[i], on) == BAR_OK) result = BAR_OK;
    }
    return result;
}

/** @brief Use the changed settings file. */
static void settings_changed(void)
{
    int i;

    close_menu(TRUE);
    read_settings();
    for (i = 0; !settings.attention && i < bar.windows.count; i++) bar.windows.entry[i].urgent = 0;
    for (i = 0; !needs_programs() && i < bar.windows.count; i++) {
        if (bar.windows.entry[i].picture <= ICON_PROGRAM(0)) bar.windows.entry[i].picture = 0;
    }
    if (win && needs_window()) renew_bar();
    if (win) update(TRUE);
    if (timer_running) start_timer();   /* with the new interval */
}

/** @brief Handle all waiting messages of the window. */
static void handle_window(void)
{
    struct IntuiMessage *msg;

    while ((msg = (struct IntuiMessage *)GetMsg(win->UserPort))) {
        ULONG class = msg->Class;
        UWORD code = msg->Code;
        int x = msg->MouseX, y = msg->MouseY;

        ReplyMsg((struct Message *)msg);
        if (class == IDCMP_CHANGEWINDOW) redraw();
        else handle(class, code, x, y);
    }
}

/** @brief Read an icon that is needed and draw what shows it. */
static void load_icon(void)
{
    int app = icons_load(), i;
    BOOL shown = FALSE;

    if (app == -1) return;
    if (app >= 0) menu_icon(app);
    switchwin_icon(app);
    for (i = 0; i < bar.windows.count; i++)
        shown |= bar.windows.entry[i].app == app || bar.windows.entry[i].picture == app;
    for (i = 0; i < bar.quick_count; i++) {
        if (bar.quick[i] != app) continue;
        shown = TRUE;
        canvas.pressed_count = -1;
    }
    if (shown) redraw();
}

/** @brief Wait for events until Ctrl-C. */
static void run(void)
{
    ULONG timersig = 1UL << timer_port->mp_SigBit;
    ULONG appsig = apps_bit != -1 ? 1UL << apps_bit : 0;
    ULONG got = 0;

    update(TRUE);
    connect_appdb();
    update_applets();
    start_timer();
    while (!(got & SIGBREAKF_CTRL_C)) {
        ULONG mask = (win ? 1UL << win->UserPort->mp_SigBit : 0) | timersig |
                     wbnotify_signal() | menu_signals() | context_signal() | calwin_signal() |
                     switchwin_signal() | appsig |
                     (restart_ask ? 1UL << restart_ask->UserPort->mp_SigBit : 0) |
                     prefsfile_signal() | themefile_signal() | commodity_signals() | server_signal() |
                     rexx_signal() | drops_signal() | SIGBREAKF_CTRL_C;

        /* do not wait while icons have to be read */
        got = win && (icons_waiting() || server_waiting() || nameless_window() >= 0) ? SetSignal(0, mask) & mask : Wait(mask);
        handle_notify();
        if (win) handle_window();
        if (win) handle_drops();
        if (menu_is_open()) menu_action(menu_events());
        if (restart_ask) handle_restart();
        if (context_is_open()) context_action(context_events());
        if (calwin_is_open() && !calwin_events()) close_menu(TRUE);
        if (switchwin_is_open()) {
            SwitchAction action = switchwin_events();

            if (action == SWITCH_CHOOSE) switch_now();
            else if (action == SWITCH_CANCEL) close_menu(TRUE);
        }
        if (server_events()) symbols_changed();
        if (rexx_events()) symbols_changed();
        if (got & appsig) get_apps();
        if (got & themefile_signal()) restyle = TRUE;   /* perhaps only a picture is another one */
        if (got & (prefsfile_signal() | themefile_signal())) settings_changed();
        if (got & prefsfile_signal()) update_applets();
        if ((got & commodity_signals()) && !handle_commodity()) break;
        if (timer_running && CheckIO((struct IORequest *)timer)) {
            WaitIO((struct IORequest *)timer);
            timer_running = FALSE;
            tick();
            /* without a bar there is nothing to look at */
            if (win || tries > 0) start_timer();
        }
        if (win && icons_waiting()) {
            load_icon();
        } else if (win && server_waiting()) {
            server_load();
            redraw();
        } else if (win && nameless_window() >= 0) {
            find_program(nameless_window());
        }
    }
}

/**
 * @brief Program start, from the Shell or the Workbench.
 * @param argc Number of arguments, 0 when started from the Workbench.
 * @param argv Unused, see read_args().
 * @return A DOS return code.
 */
int main(int argc, char **argv)
{
    int rc = RETURN_OK;

    if (argc > 0 && !read_args()) return RETURN_ERROR;
    locale_open();
    clock_open();
    if (single_instance()) {
        if (setup()) run();
        else rc = RETURN_FAIL;
    }
    cleanup();
    clock_close();
    locale_close();
    return rc;
}
