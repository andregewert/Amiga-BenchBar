/**
 * @file colour.c
 * @brief Colours in the options of applets (portable).
 */
#include "colour.h"

int colour_parse(const char *text, unsigned int *colour)
{
    static const char none[] = "none";
    unsigned int value = 0;
    int i;

    for (i = 0; none[i] && (text[i] | 32) == none[i]; i++) ;
    if (!none[i] && !text[i]) {
        *colour = 0;
        return 1;
    }
    if (*text == '#') text++;
    for (i = 0; i < 6; i++) {
        char c = text[i];
        int digit = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 :
                    c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;

        if (digit < 0) return 0;
        value = value << 4 | digit;
    }
    if (text[6]) return 0;
    *colour = 0xFF000000 | value;
    return 1;
}
