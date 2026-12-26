/**
 * @file datetext.h
 * @brief Dates and times as text through locale.library.
 */
#ifndef DATETEXT_H
#define DATETEXT_H

#include <exec/types.h>
#include <dos/dos.h>
#include <libraries/locale.h>

/**
 * @brief Append a date or time to a text.
 *
 * locale.library has to be open. Not to be used by several tasks at once.
 *
 * @param[in,out] text The text; what does not fit is cut off.
 * @param size Its size.
 * @param locale The locale.
 * @param format A template of FormatDate(), e.g. one of the locale.
 * @param when The date.
 */
void datetext_append(char *text, int size, struct Locale *locale, const char *format,
                     struct DateStamp *when);

/**
 * @brief Append a time as HH:MM, for lack of a locale.
 * @param[in,out] text The text, with room for 5 more characters and NUL.
 * @param when The time.
 */
void datetext_plain(char *text, const struct DateStamp *when);

#endif
