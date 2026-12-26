/**
 * @file lookup.c
 * @brief Finds applications by name and category (portable).
 */
#include <stddef.h>
#include <string.h>

#include "desktop.h"
#include "lookup.h"

const AppEntry *lookup_name(const AppList *list, const char *name)
{
    unsigned long i;

    for (i = 0; i < list->count; i++) {
        if (!latin1_icmp(list->entry[i].id, name)) return &list->entry[i];
    }
    for (i = 0; i < list->count; i++) {
        if (!latin1_icmp(list->entry[i].name, name)) return &list->entry[i];
    }
    return NULL;
}

int lookup_category(const AppEntry *app, const char *category)
{
    const char *p = app->categories, *end;
    size_t len = strlen(category);
    char part[64];

    if (!p || !len || len >= sizeof part) return 0;
    for (; *p; p = *end ? end + 1 : end) {
        if (!(end = strchr(p, ';'))) end = p + strlen(p);
        if ((size_t)(end - p) != len) continue;
        memcpy(part, p, len);
        part[len] = 0;
        if (!latin1_icmp(part, category)) return 1;
    }
    return 0;
}
