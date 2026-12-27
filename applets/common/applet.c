/**
 * @file applet.c
 * @brief What all applets have in common: start, options, symbol, menu, timer.
 */
#include <exec/types.h>
#include <devices/timer.h>
#include <dos/dos.h>
#include <dos/dostags.h>
#include <workbench/startup.h>
#include <workbench/workbench.h>

#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/icon.h>

#include <string.h>

#include "applet.h"
#include "locale.h"

#define INTERVAL_MAX 3600   /**< most seconds between two looks */
#define RETRY        5      /**< seconds until BenchBar is looked for again */

/** Items of the menu. */
enum Item { ITEM_AGAIN = 1, ITEM_QUIT };

#ifndef APPLET_STACK
#define APPLET_STACK 16384  /**< stack of the program, more for one with a window */
#endif

/** Stack of the program (the Workbench may give only 4 KB). */
unsigned long __stack = APPLET_STACK;

struct Library *IconBase = NULL;    /**< only open while tooltypes are read */

static const AppletProgram *program;    /**< the applet */
static char click[256];             /**< command for a click, "" for none */
static LONG interval;               /**< seconds between two looks, 0: see AppletProgram.pause */
static struct MsgPort *timer_port;  /**< replies of the timer */
static struct timerequest *timer;   /**< the timer, NULL if not open */
static BOOL timer_running;          /**< whether a request is under way */
static struct BarSymbol *symbol;    /**< the symbol, NULL while there is no BenchBar */
static LONG size;                   /**< width and height of its picture */
static ULONG shown_pixels[BAR_SIZE_MAX * BAR_SIZE_MAX];     /**< picture it shows */
static LONG shown_size;             /**< size of this picture */
static char shown_hint[BAR_HINT_SIZE];      /**< hint it shows */
static struct BarMenuItem shown_menu[BAR_MENU_MAX + 1];     /**< menu it has, with these labels: */
static char shown_label[BAR_MENU_MAX][BAR_LABEL_SIZE];      /**< texts of the items */

/** All items fit into a menu, with "Quit". */
typedef char items_fit[APPLET_ITEMS + 1 <= BAR_MENU_MAX ? 1 : -1];

/**
 * @brief Take over the command for a click.
 * @param text The command; one that is too long is ignored.
 */
static void set_click(const char *text)
{
    if (strlen(text) < sizeof click) strcpy(click, text);
}

/**
 * @brief Take over the interval.
 * @param seconds The seconds, limited to what makes sense.
 */
static void set_interval(LONG seconds)
{
    interval = seconds < 1 ? 1 : seconds > INTERVAL_MAX ? INTERVAL_MAX : seconds;
}

/**
 * @brief Read the arguments of a start from the Shell.
 * @return TRUE if they are valid (else the reason was printed).
 */
static BOOL read_args(void)
{
    LONG args[2 + APPLET_OPTIONS];
    char template[160];
    struct RDArgs *rda;
    BOOL ok = TRUE;
    int i;

    memset(args, 0, sizeof args);
    strcpy(template, "CLICK/K");
    for (i = 0; program->options && program->options[i]; i++) {
        strcat(template, ",");
        strcat(template, program->options[i]);
        strcat(template, "/K");
    }
    if (program->interval) strcat(template, ",INTERVAL/K/N");
    if (!(rda = ReadArgs((STRPTR)template, args, NULL))) {
        PrintFault(IoErr(), (STRPTR)program->name);
        return FALSE;
    }
    if (args[0]) set_click((const char *)args[0]);
    for (i = 0; program->options && program->options[i]; i++) {
        if (args[1 + i] && !program->option(i, (const char *)args[1 + i])) ok = FALSE;
    }
    if (args[1 + i]) set_interval(*(LONG *)args[1 + i]);
    FreeArgs(rda);
    if (!ok) PrintFault(ERROR_BAD_NUMBER, (STRPTR)program->name);
    return ok;
}

/**
 * @brief Read the tooltypes of the program's icon, if it has one.
 * @param msg The message of the Workbench, NULL after a start from the Shell.
 */
static void read_tooltypes(const struct WBStartup *msg)
{
    char path[256];
    const char *name = path;
    struct DiskObject *icon;
    const char *value;
    LONG number;
    BPTR old, drawer;
    int i;

    if (msg) {
        if (msg->sm_NumArgs < 1) return;
        drawer = msg->sm_ArgList[0].wa_Lock;
        name = (const char *)msg->sm_ArgList[0].wa_Name;
    } else {
        /* a resident program has no drawer */
        if (!(drawer = GetProgramDir()) || !GetProgramName((STRPTR)path, sizeof path)) return;
        name = (const char *)FilePart((STRPTR)path);
    }
    if (!(IconBase = OpenLibrary((STRPTR)"icon.library", 36))) return;
    old = CurrentDir(drawer);
    if ((icon = GetDiskObject((STRPTR)name))) {
        if ((value = (const char *)FindToolType((APTR)icon->do_ToolTypes, (STRPTR)"CLICK")))
            set_click(value);
        if (program->interval &&
            (value = (const char *)FindToolType((APTR)icon->do_ToolTypes, (STRPTR)"INTERVAL")) &&
            StrToLong((STRPTR)value, &number) > 0)
            set_interval(number);
        /* a value that cannot be used is ignored: there is nowhere to complain */
        for (i = 0; program->options && program->options[i]; i++) {
            if ((value = (const char *)FindToolType((APTR)icon->do_ToolTypes, (STRPTR)program->options[i])))
                program->option(i, value);
        }
        FreeDiskObject(icon);
    }
    CurrentDir(old);
    CloseLibrary(IconBase);
    IconBase = NULL;
}

/** @brief Stop the timer. */
static void stop_timer(void)
{
    if (!timer_running) return;
    AbortIO((struct IORequest *)timer);
    WaitIO((struct IORequest *)timer);
    timer_running = FALSE;
}

/**
 * @brief Start the timer (again).
 * @param seconds When it shall report.
 */
static void start_timer(LONG seconds)
{
    stop_timer();
    timer->tr_node.io_Command = TR_ADDREQUEST;
    timer->tr_time.tv_secs = seconds;
    timer->tr_time.tv_micro = 0;
    SendIO((struct IORequest *)timer);
    timer_running = TRUE;
}

/**
 * @brief Open the timer.
 * @return TRUE on success.
 */
static BOOL open_timer(void)
{
    timer_port = CreateMsgPort();
    timer = (struct timerequest *)CreateIORequest(timer_port, sizeof *timer);
    if (timer && OpenDevice((STRPTR)TIMERNAME, UNIT_VBLANK, (struct IORequest *)timer, 0)) {
        DeleteIORequest((struct IORequest *)timer);
        timer = NULL;
    }
    return timer != NULL;
}

/** @brief Close the timer. */
static void close_timer(void)
{
    if (timer) {
        stop_timer();
        CloseDevice((struct IORequest *)timer);
        DeleteIORequest((struct IORequest *)timer);
    }
    if (timer_port) DeleteMsgPort(timer_port);
}

/** @brief Start the timer for the next look. */
static void next_look(void)
{
    start_timer(interval ? interval : program->pause());
}

/**
 * @brief Describe the menu: the items of the applet, then those of all applets.
 * @param[out] menu The menu, room for BAR_MENU_MAX items and the end.
 */
static void make_menu(struct BarMenuItem *menu)
{
    memset(menu, 0, (BAR_MENU_MAX + 1) * sizeof *menu);
    if (program->menu) menu += program->menu(menu);
    if (program->again >= 0) {
        menu->id = ITEM_AGAIN;
        menu++->label = S(program->again);
    }
    menu->id = ITEM_QUIT;
    menu->label = S(MSG_QUIT);
}

/**
 * @brief Test whether the symbol has this menu already.
 * @param menu The menu.
 * @return TRUE if it does.
 */
static BOOL same_menu(const struct BarMenuItem *menu)
{
    const struct BarMenuItem *old = shown_menu;

    for (; menu->label && old->label; menu++, old++) {
        if (menu->id != old->id || menu->flags != old->flags ||
            strncmp(menu->label, old->label, BAR_LABEL_SIZE - 1)) return FALSE;
    }
    return !menu->label && !old->label;
}

/**
 * @brief Remember the menu that the symbol has now.
 * @param menu The menu.
 */
static void keep_menu(const struct BarMenuItem *menu)
{
    int i;

    memcpy(shown_menu, menu, sizeof shown_menu);
    for (i = 0; menu[i].label; i++) {
        strncpy(shown_label[i], menu[i].label, BAR_LABEL_SIZE - 1);
        shown_menu[i].label = shown_label[i];
    }
}

/**
 * @brief Look and show the result.
 *
 * Opens the symbol if there is none; otherwise only a change is sent.
 *
 * @return enum BarResult.
 */
static LONG look(void)
{
    static ULONG pixels[BAR_SIZE_MAX * BAR_SIZE_MAX];
    struct BarMenuItem menu[BAR_MENU_MAX + 1];
    char hint[BAR_HINT_SIZE];
    struct TagItem tags[6];
    LONG result = BAR_OK;

    if (!symbol) size = bar_size();
    program->look(size, pixels, hint);
    make_menu(menu);
    if (symbol && size == shown_size && !memcmp(pixels, shown_pixels, size * size * sizeof *pixels) &&
        !strcmp(hint, shown_hint) && same_menu(menu))
        return BAR_OK;

    tags[0].ti_Tag = BAR_Pixels;
    tags[0].ti_Data = (ULONG)pixels;
    tags[1].ti_Tag = BAR_Hint;
    tags[1].ti_Data = (ULONG)hint;
    tags[2].ti_Tag = BAR_Size;
    tags[2].ti_Data = size;
    tags[3].ti_Tag = BAR_Menu;
    tags[3].ti_Data = (ULONG)menu;
    tags[4].ti_Tag = BAR_ClickMenu;
    tags[4].ti_Data = program->menu && !program->clicked && !*click;
    tags[5].ti_Tag = TAG_DONE;
    if (symbol) result = bar_set(symbol, tags);
    else symbol = bar_open(program->name, tags, &result);
    if (result == BAR_OK) {
        memcpy(shown_pixels, pixels, size * size * sizeof *pixels);
        shown_size = size;
        strcpy(shown_hint, hint);
        keep_menu(menu);
    }
    return result;
}

/** @brief Carry out the command for a click, without waiting for its end. */
static void run_click(void)
{
    BPTR in = Open((STRPTR)"NIL:", MODE_OLDFILE);

    if (in && SystemTags((STRPTR)click, SYS_Input, (ULONG)in, SYS_Output, 0, SYS_Asynch, TRUE,
                         SYS_UserShell, TRUE, TAG_DONE) == -1)
        Close(in);
}

/**
 * @brief Handle the waiting events of the symbol.
 * @return FALSE if the program shall end.
 */
static BOOL handle_events(void)
{
    struct BarEvent event;
    BOOL again = FALSE;

    while (bar_event(symbol, &event)) {
        if (event.type == BAR_EV_GONE) {
            bar_close(symbol);
            symbol = NULL;
            start_timer(RETRY);
            return event.value == BAR_GONE_QUIT;
        }
        if (event.type == BAR_EV_MENU && event.value == ITEM_QUIT) return FALSE;
        if (event.type == BAR_EV_MENU && event.value >= APPLET_ITEM_ID && program->chosen)
            program->chosen(event.value);
        if (event.type == BAR_EV_SIZE) size = event.value;
        if (event.type == BAR_EV_CLICK && *click) {
            run_click();
            continue;
        }
        if (event.type == BAR_EV_CLICK && program->clicked) program->clicked(&event);
        again = TRUE;
    }
    if (again) {
        look();
        next_look();
    }
    return TRUE;
}

/**
 * @brief Show the symbol until something ends the program.
 * @return enum BarResult: BAR_OK, or why there can be no symbol.
 */
static LONG run(void)
{
    ULONG timersig = 1UL << timer_port->mp_SigBit;

    for (;;) {
        ULONG got, own;

        if (!timer_running) {
            LONG result = look();

            /* the other results will not change by waiting */
            if (!symbol && result != BAR_NOTRUNNING && result != BAR_NOMEM) return result;
            if (symbol) next_look();
            else start_timer(RETRY);
        }
        own = program->signals ? program->signals() : 0;
        got = Wait(timersig | own | SIGBREAKF_CTRL_C | (symbol ? bar_signal(symbol) : 0));
        if (got & SIGBREAKF_CTRL_C) return BAR_OK;
        if (symbol && !handle_events()) return BAR_OK;
        if (timer_running && CheckIO((struct IORequest *)timer)) {
            WaitIO((struct IORequest *)timer);
            timer_running = FALSE;
        }
        /* the next round looks; without a symbol the timer goes on trying */
        if ((got & own) && (!program->signalled || program->signalled()) && symbol) stop_timer();
    }
}

/**
 * @brief Open the catalog.
 *
 * Beside BenchBar, the catalogs are not in the drawer of the applet but in
 * that above it, so this is the drawer of the program for the moment.
 */
static void open_locale(void)
{
    BPTR own = GetProgramDir(), above = own ? ParentDir(own) : 0;

    if (above) SetProgramDir(above);
    locale_open();
    if (!above) return;
    SetProgramDir(own);
    UnLock(above);
}

int applet_main(const AppletProgram *applet, int argc, char **argv)
{
    LONG result = BAR_NOMEM;

    program = applet;
    interval = applet->interval;
    read_tooltypes(argc ? NULL : (const struct WBStartup *)argv);
    if (argc > 0 && !read_args()) return RETURN_ERROR;
    open_locale();
    if (open_timer()) result = run();
    bar_close(symbol);
    if (program->end) program->end();
    close_timer();
    /* from the Workbench there is nowhere to print to */
    if (argc > 0 && result != BAR_OK) {
        PutStr((STRPTR)S(result == BAR_EXISTS ? MSG_EXISTS : MSG_FAILED));
        PutStr((STRPTR)"\n");
    }
    locale_close();
    return result == BAR_OK ? RETURN_OK : result == BAR_EXISTS ? RETURN_WARN : RETURN_FAIL;
}
