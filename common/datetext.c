/**
 * @file datetext.c
 * @brief Dates and times as text through locale.library.
 */
#include <exec/types.h>
#include <utility/hooks.h>

#include <proto/locale.h>

#include <string.h>

#include "datetext.h"

static char *next;      /**< place for the next character */
static int room;        /**< characters that still fit, without the NUL */

/**
 * @brief Append a character; hook function of FormatDate().
 * @param hook The hook.
 * @param loc The locale.
 * @param c The character; the final NUL is left out.
 */
static void put_char(register struct Hook *hook __asm("a0"),
                     register struct Locale *loc __asm("a2"),
                     register ULONG c __asm("a1"))
{
    char ch = (char)c;

    if (!ch || room <= 0) return;
    *next++ = ch;
    room--;
}

void datetext_append(char *text, int size, struct Locale *locale, const char *format,
                     struct DateStamp *when)
{
    static struct Hook hook;
    int length = strlen(text);

    next = text + length;
    room = size - 1 - length;
    hook.h_Entry = (ULONG (*)())put_char;
    FormatDate(locale, (STRPTR)format, when, &hook);
    *next = 0;
}

void datetext_plain(char *text, const struct DateStamp *when)
{
    int hour = when->ds_Minute / 60, minute = when->ds_Minute % 60;

    text += strlen(text);
    *text++ = '0' + hour / 10;
    *text++ = '0' + hour % 10;
    *text++ = ':';
    *text++ = '0' + minute / 10;
    *text++ = '0' + minute % 10;
    *text = 0;
}
