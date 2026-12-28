/**
 * @file packlist.c
 * @brief Sorts applications and packs them into one block (portable).
 */
#include <stddef.h>
#include <string.h>

#include "deskfile.h"
#include "desktop.h"
#include "natsort.h"
#include "packlist.h"

/** Offsets of the strings in AppEntry. */
static const unsigned char strings[] = {
    offsetof(AppEntry, id), offsetof(AppEntry, name), offsetof(AppEntry, generic_name),
    offsetof(AppEntry, comment), offsetof(AppEntry, icon), offsetof(AppEntry, program),
    offsetof(AppEntry, command), offsetof(AppEntry, path), offsetof(AppEntry, categories),
    offsetof(AppEntry, task_name), offsetof(AppEntry, window_title),
    offsetof(AppEntry, category), offsetof(AppEntry, mime_types)
};

/** Number of strings in AppEntry. */
#define NSTRINGS ((int)(sizeof strings / sizeof strings[0]))

/** One of the strings of an AppEntry. */
#define STRING(e, i) (*(const char **)((char *)(e) + strings[i]))

void packlist_insert(AppNode **first, AppNode *node)
{
    const char *categories = node->app.categories;

    node->app.category = deskfile_category_name(deskfile_category(categories ? categories : ""));
    while (*first && natural_compare((*first)->app.name, node->app.name) <= 0)
        first = &(*first)->next;
    node->next = *first;
    *first = node;
}

unsigned long packlist_size(const AppNode *first)
{
    unsigned long size = sizeof(AppList);
    int i;

    for (; first; first = first->next) {
        size += sizeof(AppEntry *) + sizeof(AppEntry);
        for (i = 0; i < NSTRINGS; i++) {
            const char *s = STRING(&first->app, i);
            if (s) size += strlen(s) + 1;
        }
    }
    return size;
}

/**
 * @brief Turn the positions of the files into places without gaps.
 * @param e The applications, sorted by name.
 * @param count Their number.
 */
static void number_quick(AppEntry *e, unsigned long count)
{
    unsigned long i, best, place = 0;

    /* places that are assigned already are above QUICK_LAST meanwhile */
    for (;;) {
        for (i = 0, best = count; i < count; i++) {
            if (e[i].quick && e[i].quick <= QUICK_LAST &&
                (best == count || e[i].quick < e[best].quick))
                best = i;
        }
        if (best == count) break;
        e[best].quick = QUICK_LAST + ++place;
    }
    for (i = 0; i < count; i++) {
        if (e[i].quick) e[i].quick -= QUICK_LAST;
    }
}

const AppList *packlist_write(const AppNode *first, void *block)
{
    AppList *list = block;
    const AppEntry **entry = (const AppEntry **)(list + 1);
    const AppNode *n;
    AppEntry *all, *e;
    char *text;
    int i;

    list->version = APPDB_VERSION;
    list->count = 0;
    list->entry = entry;
    for (n = first; n; n = n->next) list->count++;
    all = e = (AppEntry *)(entry + list->count);
    text = (char *)(all + list->count);
    for (n = first; n; n = n->next, e++) {
        *entry++ = e;
        *e = n->app;
        for (i = 0; i < NSTRINGS; i++) {
            const char *s = STRING(e, i);
            if (!s) continue;
            strcpy(text, s);
            STRING(e, i) = text;
            text += strlen(text) + 1;
        }
    }
    number_quick(all, list->count);
    return list;
}

int packlist_order(const AppList *list, unsigned long app, unsigned long place, short *order,
                   int max)
{
    unsigned long i, p;
    int n = 0;

    for (p = 1;; p++) {
        for (i = 0; i < list->count && list->entry[i]->quick != p; i++) ;
        if (place && (unsigned long)n + 1 == place) {
            if (n == max) return -1;
            order[n++] = (short)app;
        }
        if (i == list->count) break;
        if (i == app) continue;
        if (n == max) return -1;
        order[n++] = (short)i;
    }
    if (place > (unsigned long)n) {     /* behind the last one */
        if (n == max) return -1;
        order[n++] = (short)app;
    }
    return n;
}
