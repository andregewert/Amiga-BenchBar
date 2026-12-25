/**
 * @file clock.c
 * @brief Text of the clock and names for the calendar, from the user's locale.
 *
 * Uses the short formats, the time without seconds. Without locale.library the
 * time is shown as HH:MM and there is no date.
 */
#include <exec/types.h>
#include <dos/dos.h>
#include <libraries/locale.h>
#include <utility/hooks.h>

#include <proto/dos.h>
#include <proto/locale.h>

#include <string.h>

#include "clock.h"
#include "timeformat.h"

static struct Locale *locale;       /**< the user's formats or NULL */
static char time_format[64];        /**< the time format without seconds */
static char text[80];               /**< the text */
static char *out = text;            /**< the text that is being written */
static int room;                    /**< its size */
static int length;                  /**< characters in it so far */
static char long_date[80];          /**< text of clock_long_date() */
static LONG shown_minute = -1;      /**< minute of the text, -1: no text yet */
static LONG shown_day;              /**< day of the text */
static BOOL shown_date;             /**< whether the text has the date */

void clock_open(void)
{
    if (LocaleBase) locale = OpenLocale(NULL);
    if (locale)
        timeformat_no_seconds((const char *)locale->loc_ShortTimeFormat, time_format,
                              sizeof time_format);
}

void clock_close(void)
{
    if (locale) CloseLocale(locale);
    locale = NULL;
}

/**
 * @brief Append a character to the text; hook function of FormatDate().
 * @param hook The hook.
 * @param loc The locale.
 * @param c The character; the final NUL is left out.
 */
static void put_char(register struct Hook *hook __asm("a0"),
                     register struct Locale *loc __asm("a2"),
                     register ULONG c __asm("a1"))
{
    char ch = (char)c;

    if (ch && length < room - 1) out[length++] = ch;
}

/**
 * @brief Append a date or time.
 * @param format The template of FormatDate().
 * @param now The date.
 */
static void append(const char *format, struct DateStamp *now)
{
    static struct Hook hook;

    hook.h_Entry = (ULONG (*)())put_char;
    FormatDate(locale, (STRPTR)format, now, &hook);
}

BOOL clock_update(BOOL date)
{
    struct DateStamp now;

    DateStamp(&now);
    if (now.ds_Minute == shown_minute && now.ds_Days == shown_day && date == shown_date)
        return FALSE;
    shown_minute = now.ds_Minute;
    shown_day = now.ds_Days;
    shown_date = date;
    out = text;
    room = sizeof text;
    length = 0;
    if (locale) {
        if (date) {
            append((const char *)locale->loc_ShortDateFormat, &now);
            append("  ", &now);
        }
        append(time_format, &now);
    } else {
        int hour = now.ds_Minute / 60, minute = now.ds_Minute % 60;

        text[length++] = '0' + hour / 10;
        text[length++] = '0' + hour % 10;
        text[length++] = ':';
        text[length++] = '0' + minute / 10;
        text[length++] = '0' + minute % 10;
    }
    text[length] = 0;
    return TRUE;
}

const char *clock_text(void)
{
    return text;
}

const char *clock_long_date(void)
{
    struct DateStamp now;

    out = long_date;
    room = sizeof long_date;
    length = 0;
    if (locale) {
        DateStamp(&now);
        append((const char *)locale->loc_DateFormat, &now);
    }
    long_date[length] = 0;
    return long_date;
}

const char *clock_month(int month)
{
    return locale ? (const char *)GetLocaleStr(locale, MON_1 + month - 1) : NULL;
}

const char *clock_weekday(int day)
{
    return locale ? (const char *)GetLocaleStr(locale, ABDAY_1 + day) : NULL;
}

int clock_first_weekday(void)
{
    return locale && locale->loc_CalendarType <= CT_7SAT ? locale->loc_CalendarType - CT_7SUN : 0;
}
