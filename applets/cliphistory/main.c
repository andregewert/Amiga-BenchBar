/**
 * @file main.c
 * @brief ClipHistory: keeps the texts that were copied last, to copy them again.
 *
 * The menu of its symbol shows the beginnings of the texts, the newest first.
 * Choosing one puts it into the clipboard again. They are only kept in memory
 * and never written to disk, as there may be a password among them. The option
 * CLICK is described in applets/common/applet.h.
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
 */
#include <exec/types.h>

#include <proto/exec.h>

#include <string.h>

#include "applet.h"
#include "clipdev.h"
#include "clippic.h"
#include "clips.h"
#include "locale.h"

#define APPNAME      "ClipHistory"          /**< name of the program and of its symbol */
#define VERSION_TEXT "0.1 (25.12.2026)"     /**< version for $VER */
#define ITEM_CLEAR   APPLET_ITEM_ID         /**< id of "Clear"; a text has this and its number */

/** Version string for the Version command. */
static const char verstag[] __attribute__((used)) = "$VER: " APPNAME " " VERSION_TEXT;

/** The labels fit into the menu, and the texts with "Clear", too. */
typedef char sizes_match[CLIP_LABEL == BAR_LABEL_SIZE && CLIPS_MAX + 1 <= APPLET_ITEMS ? 1 : -1];

static Clips clips;     /**< the texts */
static BOOL watching;   /**< whether the clipboard is open */

/** @brief Forget all texts. */
static void clear(void)
{
    char *text;

    while ((text = clips_drop(&clips))) FreeVec(text);
}

/**
 * @brief Take over what is new, and describe the symbol; see AppletProgram.look.
 * @param size Width and height of the picture.
 * @param[out] pixels The picture.
 * @param[out] hint The newest text.
 */
static void look(int size, ULONG *pixels, char *hint)
{
    if (clipdev_changed()) {
        LONG length;
        char *text = clipdev_read(&length);

        if (text) FreeVec(clips_add(&clips, text, length));
    }
    clip_picture(clips.count > 0, size, pixels);
    *hint = 0;
    strncat(hint, S(!watching ? MSG_NODEVICE : clips.count ? MSG_NEWEST : MSG_EMPTY),
            BAR_HINT_SIZE - CLIP_LABEL - 2);
    if (!clips.count) return;
    strcat(hint, " ");
    strcat(hint, clips.clip[0].label);
}

/**
 * @brief The clipboard reports changes, so nobody has to ask; see AppletProgram.pause.
 * @return An hour.
 */
static LONG hour(void)
{
    return 3600;
}

/**
 * @brief The texts and "Clear", see AppletProgram.menu.
 * @param[out] items The items.
 * @return Their number.
 */
static int menu(struct BarMenuItem *items)
{
    int i;

    for (i = 0; i < clips.count; i++) {
        items[i].id = ITEM_CLEAR + clips.clip[i].number;
        items[i].label = clips.clip[i].label;
    }
    items[i].id = ITEM_CLEAR;
    items[i].label = S(MSG_CLEAR);
    items[i].flags = clips.count ? BAR_ITEM_LINE : BAR_ITEM_DISABLED;
    return i + 1;
}

/**
 * @brief Copy a text again, or forget all; see AppletProgram.chosen.
 *
 * The change of the clipboard is reported and moves the text to the front.
 *
 * @param id The item.
 */
static void chosen(ULONG id)
{
    const Clip *clip = clips_find(&clips, id - ITEM_CLEAR);

    if (id == ITEM_CLEAR) clear();
    else if (clip) clipdev_write(clip->text, clip->length);
}

/**
 * @brief Program start, from the Shell or the Workbench.
 * @param argc Number of arguments, 0 when started from the Workbench.
 * @param argv The message of the Workbench then.
 * @return A DOS return code.
 */
int main(int argc, char **argv)
{
    static const AppletProgram cliphistory = {
        .name = APPNAME, .again = -1, .pause = hour, .look = look,
        .menu = menu, .chosen = chosen, .signals = clipdev_signal
    };
    int rc;

    /* if this fails, the hint says so */
    watching = clipdev_open();
    rc = applet_main(&cliphistory, argc, argv);
    clipdev_close();
    clear();
    return rc;
}
