/**
 * @file SymbolTest.c
 * @brief Example for benchbar.h: a coloured disc beside the clock.
 *
 * For the Shell. A click changes the colour, the context menu has some items
 * to try out, and everything that happens is printed. Start it several times
 * with different names to get several symbols. When BenchBar ends, it waits
 * for the next one. Ctrl-C ends it. The window that is active at the start,
 * usually that of the Shell, can be reported as in need of attention.
 *
 * NAME is the name of the symbol, IMAGE a file to be used instead of the disc.
 * LEAVE ends the program after ten seconds without removing the symbol,
 * which is a mistake that BenchBar has to cope with.
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
 */
#include <dos/dos.h>
#include <dos/rdargs.h>
#include <intuition/intuitionbase.h>

#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/intuition.h>

#include "benchbar.h"

/** Items of the menu. */
enum Item { ITEM_COLOUR = 1, ITEM_BUSY, ITEM_REPORT, ITEM_END, ITEM_NOMENU, ITEM_QUIT };

/** The menu. */
static const struct BarMenuItem menu[] = {
    { ITEM_COLOUR, "Next colour", FALSE },
    { ITEM_BUSY, "Do not listen for 10 seconds", FALSE },
    { ITEM_REPORT, "Report the Shell in 5 seconds", FALSE },
    { ITEM_END, "End this report", FALSE },
    { 0, "Cannot be chosen", TRUE },
    { ITEM_NOMENU, "Remove this menu", FALSE },
    { ITEM_QUIT, "Quit", FALSE },
    { 0, NULL, FALSE }
};

struct IntuitionBase *IntuitionBase = NULL;     /**< only for the active window */
static const struct Window *shell;      /**< the window that was active at the start */

static ULONG pixels[BAR_SIZE_MAX * BAR_SIZE_MAX];   /**< the disc */

/**
 * @brief Draw the disc.
 * @param colour Number of the colour.
 * @param size Its width and height.
 */
static void draw_disc(int colour, int size)
{
    static const ULONG colours[] = { 0xFFD03030, 0xFF30A040, 0xFF3060D0, 0xFFE0B020 };
    int x, y;

    for (y = 0; y < size; y++) {
        for (x = 0; x < size; x++) {
            /* twice the distance from the centre, squared */
            int dx = 2 * x - size + 1, dy = 2 * y - size + 1;
            int d = dx * dx + dy * dy;

            pixels[y * size + x] = d < size * size / 2 ? colours[colour & 3] :
                                   d < size * size * 3 / 4 ? 0xFF202020 : 0;
        }
    }
}

/**
 * @brief Show the symbol until something ends it.
 * @param name Its name.
 * @param image File of the picture or NULL.
 * @param leave Whether to end without bar_close().
 * @return FALSE if the program shall end, TRUE if it shall try again.
 */
static BOOL show(const char *name, const char *image, BOOL leave)
{
    struct TagItem tags[] = {
        { image ? BAR_ImageFile : BAR_Pixels, image ? (ULONG)image : (ULONG)pixels },
        { BAR_Hint, (ULONG)name },
        { BAR_Menu, (ULONG)menu },
        { BAR_Size, bar_size() },
        { TAG_DONE, 0 }
    };
    struct TagItem change[] = { { BAR_Pixels, (ULONG)pixels }, { BAR_Size, tags[3].ti_Data }, { TAG_DONE, 0 } };
    struct TagItem no_menu[] = { { BAR_Menu, 0 }, { TAG_DONE, 0 } };
    struct BarEvent event;
    struct BarSymbol *symbol;
    BOOL done = FALSE, again = FALSE;
    LONG result;
    int colour = 0;

    draw_disc(colour, tags[3].ti_Data);
    if (!(symbol = bar_open(name, tags, &result))) {
        if (result == BAR_NOTRUNNING) return TRUE;
        Printf((STRPTR)"No symbol, result %ld\n", result);
        return FALSE;
    }
    PutStr((STRPTR)"The symbol is there\n");
    if (leave) {
        Delay(10 * TICKS_PER_SECOND);
        PutStr((STRPTR)"Ending without removing it\n");
        return FALSE;
    }
    while (!done) {
        if (Wait(bar_signal(symbol) | SIGBREAKF_CTRL_C) & SIGBREAKF_CTRL_C) done = TRUE;
        while (bar_event(symbol, &event)) {
            if (event.type == BAR_EV_CLICK)
                Printf((STRPTR)"Click, symbol at %ld,%ld, size %ld*%ld\n", (LONG)event.left,
                       (LONG)event.top, (LONG)event.width, (LONG)event.height);
            if (event.type == BAR_EV_MENU) Printf((STRPTR)"Menu item %ld\n", event.value);
            if (event.type == BAR_EV_CLICK ||
                (event.type == BAR_EV_MENU && event.value == ITEM_COLOUR)) {
                draw_disc(++colour, change[1].ti_Data);
                bar_set(symbol, change);
            } else if (event.type == BAR_EV_SIZE) {
                Printf((STRPTR)"Symbols have %ld pixels now\n", event.value);
                change[1].ti_Data = event.value;
                draw_disc(colour, event.value);
                if (!image) bar_set(symbol, change);
            } else if (event.type == BAR_EV_GONE) {
                again = event.value == BAR_GONE_QUIT;
                PutStr((STRPTR)(again ? "BenchBar has ended\n" : "Removed by the user\n"));
                done = TRUE;
            } else if (event.value == ITEM_BUSY) {
                Delay(10 * TICKS_PER_SECOND);
            } else if (event.value == ITEM_REPORT || event.value == ITEM_END) {
                if (event.value == ITEM_REPORT) Delay(5 * TICKS_PER_SECOND);
                Printf((STRPTR)"Reported, result %ld\n",
                       bar_attention(shell, event.value == ITEM_REPORT));
            } else if (event.value == ITEM_NOMENU) {
                bar_set(symbol, no_menu);
            } else if (event.value == ITEM_QUIT) {
                done = TRUE;
            }
        }
    }
    bar_close(symbol);
    return again;
}

/**
 * @brief Program start.
 * @return A DOS return code.
 */
int main(void)
{
    LONG args[3] = { (LONG)"SymbolTest", 0, FALSE };
    struct RDArgs *rda = ReadArgs((STRPTR)"NAME,IMAGE/K,LEAVE/S", args, NULL);
    int i;

    if (!rda) {
        PrintFault(IoErr(), (STRPTR)"SymbolTest");
        return RETURN_ERROR;
    }
    if ((IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 36)))
        shell = IntuitionBase->ActiveWindow;    /* only compared */
    while (show((const char *)args[0], (const char *)args[1], args[2] != 0)) {
        PutStr((STRPTR)"Waiting for BenchBar\n");
        for (i = 0; i < 50 && !CheckSignal(SIGBREAKF_CTRL_C); i++) Delay(TICKS_PER_SECOND / 10);
        if (i < 50) break;
    }
    if (IntuitionBase) CloseLibrary((struct Library *)IntuitionBase);
    FreeArgs(rda);
    return RETURN_OK;
}
