/**
 * @file packlist.c
 * @brief Sorts applications and packs them into one block (portable).
 */
#include <stddef.h>
#include <string.h>

#include "desktop.h"
#include "packlist.h"

/** Offsets of the strings in AppEntry. */
static const unsigned char strings[] = {
    offsetof(AppEntry, id), offsetof(AppEntry, name), offsetof(AppEntry, generic_name),
    offsetof(AppEntry, comment), offsetof(AppEntry, icon), offsetof(AppEntry, program),
    offsetof(AppEntry, command), offsetof(AppEntry, path), offsetof(AppEntry, categories),
    offsetof(AppEntry, task_name), offsetof(AppEntry, window_title)
};

/** Number of strings in AppEntry. */
#define NSTRINGS ((int)(sizeof strings / sizeof strings[0]))

/** One of the strings of an AppEntry. */
#define STRING(e, i) (*(const char **)((char *)(e) + strings[i]))

void packlist_insert(AppNode **first, AppNode *node)
{
    while (*first && latin1_collate((*first)->app.name, node->app.name) <= 0)
        first = &(*first)->next;
    node->next = *first;
    *first = node;
}

unsigned long packlist_size(const AppNode *first)
{
    unsigned long size = sizeof(AppList);
    int i;

    for (; first; first = first->next) {
        size += sizeof(AppEntry);
        for (i = 0; i < NSTRINGS; i++) {
            const char *s = STRING(&first->app, i);
            if (s) size += strlen(s) + 1;
        }
    }
    return size;
}

const AppList *packlist_write(const AppNode *first, void *block)
{
    AppList *list = block;
    AppEntry *e = (AppEntry *)(list + 1);
    const AppNode *n;
    char *text;
    int i;

    list->count = 0;
    list->entry = e;
    for (n = first; n; n = n->next) list->count++;
    text = (char *)(e + list->count);
    for (n = first; n; n = n->next, e++) {
        *e = n->app;
        for (i = 0; i < NSTRINGS; i++) {
            const char *s = STRING(e, i);
            if (!s) continue;
            strcpy(text, s);
            STRING(e, i) = text;
            text += strlen(text) + 1;
        }
    }
    return list;
}
