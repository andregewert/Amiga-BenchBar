/**
 * @file main.c
 * @brief Notes: a sheet for notes beside the clock.
 *
 * A click on the symbol opens or closes the window. There is only one text,
 * a plain file (NOTES_FILE), and it is saved without being asked. With the
 * option CLICK, described in applets/common/applet.h, a click carries out a
 * command instead, e.g. another editor. BORDERLESS=YES gives the window neither
 * title nor border.
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
 */
#include <exec/types.h>

#include <proto/utility.h>

#include <string.h>

#include "applet.h"
#include "label.h"
#include "locale.h"
#include "notepic.h"
#include "notewin.h"

#define APPNAME      "Notes"                /**< name of the program and of its symbol */
#define VERSION_TEXT "1.0 (29.12.2026)"     /**< version for $VER */

/** Version string for the Version command. */
static const char verstag[] __attribute__((used)) = "$VER: " APPNAME " " VERSION_TEXT;

/** Its own option, and the end of the list. */
static const char *const options[] = { "BORDERLESS", NULL };

static BOOL borderless;     /**< BORDERLESS=YES: a window without title and border */

/**
 * @brief Take over the option, see AppletProgram.option.
 * @param i Its number, always 0.
 * @param value YES or NO.
 * @return FALSE if it is something else.
 */
static BOOL set_option(int i, const char *value)
{
    borderless = !Stricmp((STRPTR)value, (STRPTR)"YES");
    return borderless || !Stricmp((STRPTR)value, (STRPTR)"NO");
}

/**
 * @brief Describe the symbol, see AppletProgram.look.
 * @param size Width and height of the picture.
 * @param[out] pixels The picture.
 * @param[out] hint The beginning of the text.
 */
static void look(int size, ULONG *pixels, char *hint)
{
    const char *text = notewin_text();
    BOOL written = text && label_make(text, strlen(text), hint, BAR_HINT_SIZE);

    if (!written) {
        *hint = 0;
        strncat(hint, S(MSG_EMPTY), BAR_HINT_SIZE - 1);
    }
    note_picture(written, size, pixels);
}

/**
 * @brief Nothing changes by itself, see AppletProgram.pause.
 * @return An hour.
 */
static LONG hour(void)
{
    return 3600;
}

/**
 * @brief Open or close the window, see AppletProgram.clicked.
 * @param event The click.
 */
static void clicked(const struct BarEvent *event)
{
    NotesBox symbol;

    if (notewin_is_open()) {
        notewin_close(FALSE);
        return;
    }
    symbol.left = event->left;
    symbol.top = event->top;
    symbol.width = event->width;
    symbol.height = event->height;
    notewin_open(&symbol, borderless);
}

/** @brief Save the text and close the window, see AppletProgram.end. */
static void end(void)
{
    notewin_close(TRUE);
}

/**
 * @brief Program start, from the Shell or the Workbench.
 * @param argc Number of arguments, 0 when started from the Workbench.
 * @param argv The message of the Workbench then.
 * @return A DOS return code.
 */
int main(int argc, char **argv)
{
    static const AppletProgram notes = {
        .name = APPNAME, .again = -1, .pause = hour, .look = look, .signals = notewin_signal,
        .signalled = notewin_handle, .clicked = clicked, .end = end,
        .options = options, .option = set_option
    };
    int rc;

    notewin_load();
    rc = applet_main(&notes, argc, argv);
    notewin_free();
    return rc;
}
