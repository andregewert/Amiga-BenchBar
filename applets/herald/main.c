/**
 * @file main.c
 * @brief HeraldCenter: shows beside the clock of BenchBar whether the
 *        notification server Herald keeps unread messages.
 *
 * A click opens or closes the notification center of Herald. Herald itself is
 * by Marcus Gerards (Aminet, util/cdity); the applet never starts it and works
 * as soon as it is running. The options are described in
 * applets/common/applet.h.
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
 */
#include <exec/types.h>

#include <proto/utility.h>

#include "applet.h"
#include "bubble.h"
#include "locale.h"
#include "talk.h"

#define APPNAME      "HeraldCenter"         /**< name of the program and of its symbol */
#define VERSION_TEXT "1.0 (29.12.2026)"     /**< version for $VER */
#define ITEM_OPEN    APPLET_ITEM_ID         /**< menu: open the center */

/** Version string for the Version command. */
static const char verstag[] __attribute__((used)) = "$VER: " APPNAME " " VERSION_TEXT;

static BOOL answered;   /**< whether an answer is the reason for the next look: do not ask again then */

/**
 * @brief Show what is known and ask again, see AppletProgram.look.
 * @param size Width and height of the picture.
 * @param[out] pixels The picture.
 * @param[out] hint The number of unread messages.
 */
static void look(int size, ULONG *pixels, char *hint)
{
    LONG unread;

    if (!answered) talk_ask();
    answered = FALSE;
    unread = talk_unread();
    SNPrintf((STRPTR)hint, BAR_HINT_SIZE,
             (STRPTR)S(unread == BUBBLE_OFF ? MSG_NOHERALD : !unread ? MSG_NONE : unread == 1 ? MSG_ONE : MSG_MANY),
             unread);
    bubble_picture(unread, size, pixels);
}

/**
 * @brief Take the answer of Herald, see AppletProgram.signalled.
 * @return Whether to look.
 */
static BOOL signalled(void)
{
    if (talk_answers()) answered = TRUE;
    return answered;
}

/**
 * @brief Describe the item of the menu, see AppletProgram.menu.
 * @param[out] items The items.
 * @return Their number.
 */
static int menu(struct BarMenuItem *items)
{
    items[0].id = ITEM_OPEN;
    items[0].label = S(MSG_OPEN);
    items[0].flags = talk_unread() == BUBBLE_OFF ? BAR_ITEM_DISABLED : 0;
    return 1;
}

/**
 * @brief The item of the menu was chosen, see AppletProgram.chosen.
 * @param id Its id.
 */
static void chosen(ULONG id)
{
    if (id == ITEM_OPEN) talk_center(FALSE);
}

/**
 * @brief The symbol was clicked, see AppletProgram.clicked.
 * @param event The click.
 */
static void clicked(const struct BarEvent *event)
{
    (void)event;
    talk_center(TRUE);
}

/**
 * @brief Program start, from the Shell or the Workbench.
 * @param argc Number of arguments, 0 when started from the Workbench.
 * @param argv The message of the Workbench then.
 * @return A DOS return code.
 */
int main(int argc, char **argv)
{
    static const AppletProgram center = {
        .name = APPNAME, .again = -1, .interval = 3, .look = look, .menu = menu, .chosen = chosen,
        .signals = talk_signal, .signalled = signalled, .clicked = clicked, .end = talk_close
    };

    return applet_main(&center, argc, argv);
}
