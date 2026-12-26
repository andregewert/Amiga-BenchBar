/**
 * @file applets.c
 * @brief The applets that the bar starts, and their order (portable).
 */
#include <string.h>

#include "applets.h"

/**
 * @brief Convert a letter to lower case (ISO-8859-1).
 * @param c The character.
 * @return The converted character.
 */
static int lower(unsigned char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7) ? c + 32 : c;
}

int applets_same(const char *a, const char *b)
{
    for (; *a && *b; a++, b++) {
        if (lower(*a) != lower(*b)) return 0;
    }
    return *a == *b;
}

int applets_find(const AppletList *l, const char *name)
{
    int i;

    for (i = 0; i < l->count; i++) {
        if (applets_same(l->applet[i].name, name)) return i;
    }
    return -1;
}

int applets_add(AppletList *l, const char *name, int on)
{
    size_t len = strlen(name);
    Applet *a;

    /* what applets_read() would read as something else */
    if (!len || len >= APPLET_NAME_SIZE || strpbrk(name, ",\n") || *name == '-' ||
        *name == ' ' || name[len - 1] == ' ') return 0;
    if (l->count >= APPLET_MAX || applets_find(l, name) >= 0) return 0;
    a = &l->applet[l->count++];
    strcpy(a->name, name);
    a->on = on != 0;
    return 1;
}

void applets_read(const char *text, AppletList *l)
{
    l->count = 0;
    while (*text) {
        const char *end = text + strcspn(text, ","), *next = *end ? end + 1 : end;
        char name[APPLET_NAME_SIZE];
        int on = 1;

        while (*text == ' ' || (*text == '-' && on)) {
            if (*text++ == '-') on = 0;
        }
        while (end > text && end[-1] == ' ') end--;
        if (end - text < APPLET_NAME_SIZE && end > text) {
            memcpy(name, text, end - text);
            name[end - text] = 0;
            applets_add(l, name, on);
        }
        text = next;
    }
}

void applets_write(const AppletList *l, char *text)
{
    int i;

    for (i = 0; i < l->count; i++) {
        if (i) *text++ = ',';
        if (!l->applet[i].on) *text++ = '-';
        strcpy(text, l->applet[i].name);
        text += strlen(text);
    }
    *text = 0;
}

int applets_move(AppletList *l, int i, int step)
{
    Applet a = l->applet[i];

    if (i + step < 0 || i + step >= l->count) return i;
    l->applet[i] = l->applet[i + step];
    l->applet[i + step] = a;
    return i + step;
}
