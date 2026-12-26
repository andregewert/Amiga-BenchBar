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

#include <proto/dos.h>
#include <proto/locale.h>

#include <string.h>

#include "clock.h"
#include "datetext.h"
#include "timeformat.h"

static struct Locale *locale;       /**< the user's formats or NULL */
static char time_format[64];        /**< the time format without seconds */
static char text[80];               /**< the text */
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

BOOL clock_update(BOOL date)
{
    struct DateStamp now;

    DateStamp(&now);
    if (now.ds_Minute == shown_minute && now.ds_Days == shown_day && date == shown_date)
        return FALSE;
    shown_minute = now.ds_Minute;
    shown_day = now.ds_Days;
    shown_date = date;
    text[0] = 0;
    if (!locale) {
        datetext_plain(text, &now);
        return TRUE;
    }
    if (date) {
        datetext_append(text, sizeof text, locale, (const char *)locale->loc_ShortDateFormat, &now);
        datetext_append(text, sizeof text, locale, "  ", &now);
    }
    datetext_append(text, sizeof text, locale, time_format, &now);
    return TRUE;
}

const char *clock_text(void)
{
    return text;
}

const char *clock_long_date(void)
{
    struct DateStamp now;

    long_date[0] = 0;
    if (locale) {
        DateStamp(&now);
        datetext_append(long_date, sizeof long_date, locale, (const char *)locale->loc_DateFormat, &now);
    }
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
