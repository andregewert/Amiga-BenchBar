/**
 * @file appmatch.c
 * @brief Finds the application a window belongs to (portable).
 */
#include "appmatch.h"

/**
 * @brief Convert a letter to lower case (ISO-8859-1).
 * @param c The character.
 * @return The converted character.
 */
static int lower(int c)
{
    c &= 255;
    return (c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7) ? c + 32 : c;
}

/**
 * @brief Compare two names without case.
 * @param a First name.
 * @param b Second name.
 * @return Non-zero if they are equal.
 */
static int same(const char *a, const char *b)
{
    while (*a && lower(*a) == lower(*b)) a++, b++;
    return lower(*a) == lower(*b);
}

const char *appmatch_file(const char *path)
{
    const char *file = path;

    for (; *path; path++) {
        if (*path == ':' || *path == '/') file = path + 1;
    }
    return file;
}

int appmatch_find(const AppList *apps, const char *task, const char *title, TitleMatcher match)
{
    unsigned long i;

    if (!apps) return -1;
    if (*task) {
        for (i = 0; i < apps->count; i++) {
            if (apps->entry[i]->task_name && same(apps->entry[i]->task_name, task)) return i;
        }
        for (i = 0; i < apps->count; i++) {
            const AppEntry *e = apps->entry[i];
            if (!e->task_name && e->program && same(appmatch_file(e->program), task)) return i;
        }
    }
    for (i = 0; i < apps->count; i++) {
        if (apps->entry[i]->window_title && match(apps->entry[i]->window_title, title)) return i;
    }
    return -1;
}
