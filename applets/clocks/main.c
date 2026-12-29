/**
 * @file main.c
 * @brief PolarClock and BinaryClock: clocks as a symbol beside that of BenchBar.
 *
 * Compiled once for each of them: CLOCK_NAME is the name of the program,
 * CLOCK_FACE the function of faces.h that draws it. The hint shows the date
 * and the time as text. The menu, which a click opens, has an item that starts
 * the Time preferences. The options are described in applets/common/applet.h; the clocks have in addition
 * HOURCOLOR, MINUTECOLOR, OFFCOLOR and GROUNDCOLOR, see colour_parse().
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
 */
#include <exec/types.h>
#include <dos/dos.h>
#include <libraries/locale.h>

#include <proto/dos.h>
#include <proto/locale.h>

#include "applet.h"
#include "colour.h"
#include "datetext.h"
#include "faces.h"
#include "locale.h"
#include "timeformat.h"

#define VERSION_TEXT "1.0 (29.12.2026)"     /**< version for $VER */
#define TIME_PREFS   "SYS:Prefs/Time"       /**< sets the clock */
#define ITEM_SET     APPLET_ITEM_ID         /**< id of the item that starts it */
#define PAUSE_MAX    10     /**< seconds until a clock that was set is noticed at the latest */

/** Version string for the Version command. */
static const char verstag[] __attribute__((used)) = "$VER: " CLOCK_NAME " " VERSION_TEXT;

static FaceColours colours;     /**< the colours */

/** Names of the options, in the order that set_option() knows. */
static const char *const options[] = { "HOURCOLOR", "MINUTECOLOR", "OFFCOLOR", "GROUNDCOLOR", NULL };

/**
 * @brief Take over an option, see AppletProgram.option.
 * @param i Its number in #options.
 * @param value The colour.
 * @return FALSE if it is none.
 */
static BOOL set_option(int i, const char *value)
{
    unsigned int *const places[] = { &colours.hours, &colours.minutes, &colours.off, &colours.ground };

    return colour_parse(value, places[i]) != 0;
}

/**
 * @brief Write the date and the time as text.
 * @param[out] hint The text, room for BAR_HINT_SIZE characters.
 * @param now The date.
 */
static void describe(char *hint, struct DateStamp *now)
{
    struct Locale *locale = LocaleBase ? OpenLocale(NULL) : NULL;
    char format[64];

    hint[0] = 0;
    if (!locale) {
        datetext_plain(hint, now);
        return;
    }
    timeformat_no_seconds((const char *)locale->loc_ShortTimeFormat, format, sizeof format);
    datetext_append(hint, BAR_HINT_SIZE, locale, (const char *)locale->loc_DateFormat, now);
    datetext_append(hint, BAR_HINT_SIZE, locale, ", ", now);
    datetext_append(hint, BAR_HINT_SIZE, locale, format, now);
    CloseLocale(locale);
}

/**
 * @brief Draw the clock, see AppletProgram.look.
 * @param size Width and height of the picture.
 * @param[out] pixels The picture.
 * @param[out] hint The date and the time.
 */
static void look(int size, ULONG *pixels, char *hint)
{
    struct DateStamp now;

    DateStamp(&now);
    CLOCK_FACE(now.ds_Minute / 60, now.ds_Minute % 60, &colours, size, pixels);
    describe(hint, &now);
}

/**
 * @brief The time until the next minute, see AppletProgram.pause.
 * @return The seconds, #PAUSE_MAX at most.
 */
static LONG until_minute(void)
{
    struct DateStamp now;
    LONG seconds;

    DateStamp(&now);
    seconds = 60 - now.ds_Tick / TICKS_PER_SECOND;
    return seconds > PAUSE_MAX ? PAUSE_MAX : seconds;
}

/**
 * @brief Its item, see AppletProgram.menu.
 * @param[out] items The item.
 * @return Their number.
 */
static int menu(struct BarMenuItem *items)
{
    items->id = ITEM_SET;
    items->label = S(MSG_SET);
    return 1;
}

/**
 * @brief Carry out the item, see AppletProgram.chosen.
 * @param id The item, always #ITEM_SET.
 */
static void chosen(ULONG id)
{
    applet_run(TIME_PREFS);
}

/**
 * @brief Program start, from the Shell or the Workbench.
 * @param argc Number of arguments, 0 when started from the Workbench.
 * @param argv The message of the Workbench then.
 * @return A DOS return code.
 */
int main(int argc, char **argv)
{
    static const AppletProgram clock = {
        .name = CLOCK_NAME, .again = -1, .pause = until_minute, .look = look,
        .options = options, .option = set_option,
        .menu = menu, .chosen = chosen
    };

    colours = face_colours;
    return applet_main(&clock, argc, argv);
}
