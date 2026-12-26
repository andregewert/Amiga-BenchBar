/**
 * @file main.c
 * @brief NetStatus: shows beside the clock of BenchBar whether there is a network.
 *
 * "Connected" means that a network interface is up and has an address.
 * Whether anything can be reached through it is not tested.
 *
 * Usually BenchBar starts it as one of its applets, see src/applets.h. That is
 * a start from the Shell, so the tooltypes of the icon are read in every case;
 * arguments replace them.
 *
 * Arguments in the Shell and tooltypes:
 * - CLICK: AmigaDOS command for a click on the symbol; without it a click
 *   looks at the network at once
 * - INTERVAL: seconds between two looks, #INTERVAL_DEFAULT if it is missing
 *
 * If BenchBar is not running, NetStatus waits for it. It ends with Ctrl-C,
 * with its menu, or when the user removes the symbol.
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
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

#include "benchbar.h"
#include "locale.h"
#include "netinfo.h"
#include "netpics.h"
#include "query.h"

#define APPNAME      "NetStatus"            /**< name of the program and of its symbol */
#define VERSION_TEXT "0.1 (25.12.2026)"     /**< version for $VER */

#define INTERVAL_DEFAULT 5      /**< seconds between two looks */
#define INTERVAL_MAX     3600   /**< most seconds */
#define RETRY            5      /**< seconds until BenchBar is looked for again */

/** Items of the menu. */
enum Item { ITEM_ASK = 1, ITEM_QUIT };

/** Stack of the program (the Workbench may give only 4 KB). */
unsigned long __stack = 16384;

struct Library *IconBase = NULL;    /**< only open while tooltypes are read */

/** Version string for the Version command. */
static const char verstag[] __attribute__((used)) = "$VER: " APPNAME " " VERSION_TEXT;

static char click[256];             /**< command for a click, "" for none */
static LONG interval = INTERVAL_DEFAULT;    /**< seconds between two looks */
static struct MsgPort *timer_port;  /**< replies of the timer */
static struct timerequest *timer;   /**< the timer, NULL if not open */
static BOOL timer_running;          /**< whether a request is under way */
static struct BarSymbol *symbol;    /**< the symbol, NULL while there is no BenchBar */
static NetState shown_state;        /**< state the symbol shows */
static char shown_hint[BAR_HINT_SIZE];      /**< hint it shows */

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
    LONG args[2] = { 0, 0 };
    struct RDArgs *rda = ReadArgs((STRPTR)"CLICK/K,INTERVAL/K/N", args, NULL);

    if (!rda) {
        PrintFault(IoErr(), (STRPTR)APPNAME);
        return FALSE;
    }
    if (args[0]) set_click((const char *)args[0]);
    if (args[1]) set_interval(*(LONG *)args[1]);
    FreeArgs(rda);
    return TRUE;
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
        if ((value = (const char *)FindToolType((APTR)icon->do_ToolTypes, (STRPTR)"INTERVAL")) &&
            StrToLong((STRPTR)value, &number) > 0)
            set_interval(number);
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

/**
 * @brief Look at the network and show the result.
 *
 * Opens the symbol if there is none; otherwise only a change is sent.
 *
 * @return enum BarResult.
 */
static LONG look(void)
{
    static ULONG pixels[PICTURE_SIZE * PICTURE_SIZE];
    static const LONG labels[NET_STATES] = { MSG_NOSTACK, MSG_DOWN, MSG_UP, MSG_UNKNOWN };
    NetInterface list[NET_INTERFACES];
    struct BarMenuItem menu[3];
    char hint[BAR_HINT_SIZE];
    struct TagItem tags[4];
    LONG result = BAR_OK;
    NetState state;
    int count;

    state = net_query(list, &count);
    net_describe(hint, sizeof hint, S(labels[state]), list, count);
    if (symbol && state == shown_state && !strcmp(hint, shown_hint)) return BAR_OK;

    net_picture(state, pixels);
    tags[0].ti_Tag = BAR_Pixels;
    tags[0].ti_Data = (ULONG)pixels;
    tags[1].ti_Tag = BAR_Hint;
    tags[1].ti_Data = (ULONG)hint;
    tags[2].ti_Tag = TAG_DONE;
    if (symbol) {
        result = bar_set(symbol, tags);
    } else {
        memset(menu, 0, sizeof menu);
        menu[0].id = ITEM_ASK;
        menu[0].label = S(MSG_ASK);
        menu[1].id = ITEM_QUIT;
        menu[1].label = S(MSG_QUIT);
        tags[2].ti_Tag = BAR_Menu;
        tags[2].ti_Data = (ULONG)menu;
        tags[3].ti_Tag = TAG_DONE;
        symbol = bar_open(APPNAME, tags, &result);
    }
    if (result == BAR_OK) {
        shown_state = state;
        strcpy(shown_hint, hint);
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
        if (event.type == BAR_EV_CLICK && *click) run_click();
        else again = TRUE;
    }
    if (again) {
        look();
        start_timer(interval);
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
        ULONG got;

        if (!timer_running) {
            LONG result = look();

            /* the other results will not change by waiting */
            if (!symbol && result != BAR_NOTRUNNING && result != BAR_NOMEM) return result;
            start_timer(symbol ? interval : RETRY);
        }
        got = Wait(timersig | SIGBREAKF_CTRL_C | (symbol ? bar_signal(symbol) : 0));
        if (got & SIGBREAKF_CTRL_C) return BAR_OK;
        if (symbol && !handle_events()) return BAR_OK;
        if (timer_running && CheckIO((struct IORequest *)timer)) {
            WaitIO((struct IORequest *)timer);
            timer_running = FALSE;
        }
    }
}

/**
 * @brief Program start, from the Shell or the Workbench.
 * @param argc Number of arguments, 0 when started from the Workbench.
 * @param argv The message of the Workbench then.
 * @return A DOS return code.
 */
int main(int argc, char **argv)
{
    LONG result = BAR_NOMEM;

    read_tooltypes(argc ? NULL : (const struct WBStartup *)argv);
    if (argc > 0 && !read_args()) return RETURN_ERROR;
    locale_open();
    if (open_timer()) result = run();
    bar_close(symbol);
    close_timer();
    /* from the Workbench there is nowhere to print to */
    if (argc > 0 && result != BAR_OK) {
        PutStr((STRPTR)S(result == BAR_EXISTS ? MSG_EXISTS : MSG_FAILED));
        PutStr((STRPTR)"\n");
    }
    locale_close();
    return result == BAR_OK ? RETURN_OK : result == BAR_EXISTS ? RETURN_WARN : RETURN_FAIL;
}
