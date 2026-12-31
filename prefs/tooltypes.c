/**
 * @file tooltypes.c
 * @brief The tooltypes of an icon as lines that can be edited.
 */
#include <string.h>

#include "tooltypes.h"

/** Line before the pictures of a NewIcon; one with a single space precedes it. */
#define MARKER "*** DON'T EDIT THE FOLLOWING LINES!! ***"

/**
 * @brief Test whether a tooltype belongs to the pictures of a NewIcon.
 * @param array The tooltype in its array.
 * @return Non-zero if it does.
 */
static int is_picture(char *const *array)
{
    const char *s = *array;

    if (!strcmp(s, " ")) return array[1] && !strcmp(array[1], MARKER);
    return !strcmp(s, MARKER) || !strncmp(s, "IM1=", 4) || !strncmp(s, "IM2=", 4);
}

/**
 * @brief Test whether a tooltype is in brackets.
 * @param text The tooltype.
 * @param len Its length.
 * @return Non-zero if it is.
 */
static int in_brackets(const char *text, unsigned long len)
{
    return len >= 2 && text[0] == '(' && text[len - 1] == ')';
}

void tooltypes_set(ToolType *line, const char *text)
{
    unsigned long len = strlen(text);

    if (in_brackets(text, len)) {
        line->on = 0;
        text++;
        len -= 2;
    }
    if (len >= TOOLTYPE_SIZE) len = TOOLTYPE_SIZE - 1;
    memcpy(line->text, text, len);
    line->text[len] = 0;
}

int tooltypes_read(ToolTypes *t, char *const *array)
{
    t->count = 0;
    for (; array && *array; array++) {
        unsigned long len = strlen(*array);
        int i;

        if (is_picture(array)) continue;
        if (len - (in_brackets(*array, len) ? 2 : 0) >= TOOLTYPE_SIZE) return 0;
        if ((i = tooltypes_add(t)) < 0) return 0;
        tooltypes_set(&t->line[i], *array);
    }
    return 1;
}

int tooltypes_add(ToolTypes *t)
{
    if (t->count == TOOLTYPE_MAX) return -1;
    t->line[t->count].text[0] = 0;
    t->line[t->count].on = 1;
    return t->count++;
}

void tooltypes_remove(ToolTypes *t, int i)
{
    if (i < 0 || i >= t->count) return;
    t->count--;
    memmove(&t->line[i], &t->line[i + 1], (t->count - i) * sizeof *t->line);
}

unsigned long tooltypes_room(const ToolTypes *t, char *const *old, unsigned long *pointers)
{
    unsigned long size = 0;
    int i;

    *pointers = t->count + 1;
    for (i = 0; i < t->count; i++) size += strlen(t->line[i].text) + 3;
    for (; old && *old; old++) *pointers += is_picture(old) != 0;
    return size;
}

void tooltypes_write(const ToolTypes *t, char *const *old, char **array, char *text)
{
    int i;

    for (i = 0; i < t->count; i++) {
        const ToolType *line = &t->line[i];

        if (!*line->text) continue;
        *array++ = text;
        if (!line->on) *text++ = '(';
        strcpy(text, line->text);
        text += strlen(text);
        if (!line->on) *text++ = ')';
        *text++ = 0;
    }
    for (; old && *old; old++) {
        if (is_picture(old)) *array++ = *old;
    }
    *array = NULL;
}

int tooltypes_same(char *const *a, char *const *b)
{
    static char *const none[] = { NULL };

    if (!a) a = none;
    if (!b) b = none;
    for (; *a && *b; a++, b++) {
        if (strcmp(*a, *b)) return 0;
    }
    return !*a && !*b;
}
