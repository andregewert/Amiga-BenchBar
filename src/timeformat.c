/**
 * @file timeformat.c
 * @brief Time formats of locale.library without seconds (portable).
 */
#include <string.h>

#include "timeformat.h"

void timeformat_no_seconds(const char *format, char *out, int size)
{
    int len = 0, fixed = 0;     /* fixed: end of the last code or word in out */

    while (*format) {
        char literal[2] = { 0, 0 };
        const char *add = literal;
        char code[3] = { '%', 0, 0 };
        int n;

        if (*format == '%' && format[1]) {
            code[1] = format[1];
            format += 2;
            if (code[1] == 'S') {
                len = fixed;    /* drops the separator */
                continue;
            }
            add = code[1] == 'T' || code[1] == 'X' ? "%H:%M" :
                  code[1] == 'r' ? "%I:%M %p" : code;
        } else {
            literal[0] = *format++;
        }
        n = strlen(add);
        if (len + n >= size) break;
        memcpy(out + len, add, n);
        len += n;
        if (add != literal || !strchr(" :.,-/", literal[0])) fixed = len;
    }
    out[len] = 0;
}
