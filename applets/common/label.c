/**
 * @file label.c
 * @brief The beginning of a text in one line, for menus and hints (portable).
 */
#include <string.h>

#include "label.h"

/**
 * @brief Test whether a character is shown as a space.
 * @param c The character, ISO-8859-1.
 * @return Non-zero for blanks and control characters.
 */
static int is_blank(char c)
{
    unsigned char u = (unsigned char)c;

    return u <= ' ' || (u >= 0x7F && u <= 0xA0);
}

int label_make(const char *text, long length, char *label, int size)
{
    int n = 0, space = 0;
    long i;

    for (i = 0; i < length; i++) {
        if (is_blank(text[i])) {
            space = n > 0;
            continue;
        }
        if (n + space >= size - 1) {
            /* full, and there is more */
            n = size - 4;
            while (label[n - 1] == ' ') n--;
            memcpy(label + n, "...", 3);
            n += 3;
            break;
        }
        if (space) label[n++] = ' ';
        label[n++] = text[i];
        space = 0;
    }
    label[n] = 0;
    return n > 0;
}
