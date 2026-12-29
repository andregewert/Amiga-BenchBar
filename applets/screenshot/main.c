/**
 * @file main.c
 * @brief Screenshot: saves pictures of the Workbench screen.
 *
 * The menu of its symbol, which a click opens, offers the whole screen at once
 * or after a delay (enough to open a menu), and a part that is chosen with the
 * mouse, and opens the drawer with the pictures. These are saved without
 * asking. The lamp of the camera tells
 * the result, and the hint the name of the file or the reason of a failure.
 *
 * The option DRAWER is the drawer for the pictures; CLICK is described in
 * applets/common/applet.h.
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
 */
#include <exec/types.h>
#include <dos/dos.h>

#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>

#include <string.h>

#include "applet.h"
#include "area.h"
#include "campic.h"
#include "grab.h"
#include "locale.h"

#define APPNAME      "Screenshot"           /**< name of the program and of its symbol */
#define VERSION_TEXT "0.1 (25.12.2026)"     /**< version for $VER */

#define DELAY        5      /**< seconds of the item with a delay, also in its text */
#define RESULT       4      /**< so many seconds the lamp shows the result */
#define MENU_CLOSES  20     /**< ticks until the menu of BenchBar is gone and the windows below are drawn */
#define DAY          (24 * 60 * 60 * TICKS_PER_SECOND)  /**< ticks of a day */

/** Items of the menu. */
enum Item { ITEM_SCREEN = APPLET_ITEM_ID, ITEM_AREA, ITEM_LATER, ITEM_DRAWER };

/** Version string for the Version command. */
static const char verstag[] __attribute__((used)) = "$VER: " APPNAME " " VERSION_TEXT;

struct GfxBase *GfxBase = NULL;                 /**< graphics.library */
struct IntuitionBase *IntuitionBase = NULL;     /**< intuition.library */

static char drawer[256] = "SYS:Screenshots";    /**< where the pictures are saved */
static int lamp;                    /**< enum CameraLamp */
static ULONG until;                 /**< see ticks(): when the picture is due, or the lamp goes out */
static char last[BAR_HINT_SIZE];    /**< the last result, "" at the beginning */

/** Its own option, and the end of the list. */
static const char *const options[] = { "DRAWER", NULL };

/**
 * @brief Take over the option, see AppletProgram.option.
 * @param i Its number, always 0.
 * @param value The drawer.
 * @return FALSE if it is empty or too long.
 */
static BOOL set_option(int i, const char *value)
{
    if (!*value || strlen(value) >= sizeof drawer) return FALSE;
    strcpy(drawer, value);
    return TRUE;
}

/**
 * @brief The time; only differences make sense.
 * @return Ticks, 50 for each second.
 */
static ULONG ticks(void)
{
    struct DateStamp now;

    DateStamp(&now);
    return (ULONG)now.ds_Days * DAY + (ULONG)now.ds_Minute * 60 * TICKS_PER_SECOND + now.ds_Tick;
}

/**
 * @brief Remember a result for the hint and the lamp.
 * @param now The state of the lamp.
 * @param text Number of the text.
 * @param more What follows it.
 */
static void result(int now, LONG text, const char *more)
{
    lamp = now;
    until = ticks() + RESULT * TICKS_PER_SECOND;
    last[0] = 0;
    strncat(last, S(text), sizeof last - 1);
    strncat(last, " ", sizeof last - 1 - strlen(last));
    strncat(last, more, sizeof last - 1 - strlen(last));
}

/**
 * @brief Remember why something did not work.
 * @param text Number of the text that says what.
 * @param error The error of dos.library.
 */
static void failure(LONG text, LONG error)
{
    char reason[84];

    reason[0] = 0;
    Fault(error, NULL, (STRPTR)reason, sizeof reason);
    result(CAMERA_FAILED, text, reason);
}

/**
 * @brief Take a picture and save it.
 * @param choose Whether the user chooses an area.
 */
static void take(BOOL choose)
{
    struct Screen *screen = LockPubScreen((STRPTR)"Workbench");
    char name[SHOT_NAME];
    ShotBox box;
    LONG error;

    lamp = CAMERA_OFF;
    if (!screen) {
        failure(MSG_NOTSAVED, ERROR_OBJECT_NOT_FOUND);
        return;
    }
    error = grab_take(screen);
    box.left = box.top = 0;
    box.width = screen->Width;
    box.height = screen->Height;
    if (!error && choose) {
        int area = area_select(screen, grab_bitmap(), &box);

        if (area == AREA_CANCELLED) {
            grab_free();
            UnlockPubScreen(NULL, screen);
            return;
        }
        if (area == AREA_FAILED) error = ERROR_NO_FREE_STORE;
    }
    UnlockPubScreen(NULL, screen);
    if (!error) error = grab_save(&box, drawer, name);
    grab_free();
    if (error) failure(MSG_NOTSAVED, error);
    else result(CAMERA_SAVED, MSG_SAVED, name);
}

/**
 * @brief Take the picture if it is due, and describe the symbol; see AppletProgram.look.
 * @param size Width and height of the picture.
 * @param[out] pixels The picture.
 * @param[out] hint The last result.
 */
static void look(int size, ULONG *pixels, char *hint)
{
    LONG left = until - ticks();
    int shown;

    if (lamp == CAMERA_WAITING && left <= TICKS_PER_SECOND / 5) take(FALSE);
    else if (lamp != CAMERA_WAITING && left <= 0) lamp = CAMERA_OFF;
    /* in the picture itself the lamp shall be dark */
    shown = lamp == CAMERA_WAITING && left <= TICKS_PER_SECOND * 3 / 2 ? CAMERA_OFF : lamp;
    camera_picture(shown, size, pixels);
    *hint = 0;
    strncat(hint, lamp == CAMERA_WAITING ? S(MSG_WAITING) : *last ? last : S(MSG_READY), BAR_HINT_SIZE - 1);
}

/**
 * @brief When something changes by itself, see AppletProgram.pause.
 * @return The seconds.
 */
static LONG wait_time(void)
{
    LONG left = until - ticks();

    if (lamp == CAMERA_OFF) return 3600;
    /* one second before the picture the lamp has to go out */
    if (lamp == CAMERA_WAITING) left -= TICKS_PER_SECOND;
    left = (left + TICKS_PER_SECOND / 2) / TICKS_PER_SECOND;
    return left > 1 ? left : 1;
}

/**
 * @brief Its items, see AppletProgram.menu.
 * @param[out] items The items.
 * @return Their number.
 */
static int menu(struct BarMenuItem *items)
{
    int i;

    for (i = 0; i <= ITEM_DRAWER - ITEM_SCREEN; i++) {
        items[i].id = ITEM_SCREEN + i;
        items[i].label = S(MSG_SCREEN + i);
    }
    return i;
}

/**
 * @brief Carry out an item, see AppletProgram.chosen.
 * @param id The item.
 */
static void chosen(ULONG id)
{
    if (id == ITEM_LATER) {
        lamp = CAMERA_WAITING;
        until = ticks() + DELAY * TICKS_PER_SECOND;
    } else if (id == ITEM_DRAWER) {
        LONG error = grab_show_drawer(drawer);

        if (error) failure(MSG_NOTOPENED, error);
    } else {
        Delay(MENU_CLOSES);
        take(id == ITEM_AREA);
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
    static const AppletProgram screenshot = {
        .name = APPNAME, .again = -1, .pause = wait_time, .look = look,
        .options = options, .option = set_option, .menu = menu, .chosen = chosen
    };
    int rc = RETURN_FAIL;

    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 39);
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 39);
    if (GfxBase && IntuitionBase) rc = applet_main(&screenshot, argc, argv);
    if (IntuitionBase) CloseLibrary((struct Library *)IntuitionBase);
    if (GfxBase) CloseLibrary((struct Library *)GfxBase);
    return rc;
}
