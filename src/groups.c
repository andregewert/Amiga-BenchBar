/**
 * @file groups.c
 * @brief Windows of the same program that share a button (portable).
 */
#include "groups.h"

/**
 * @brief Test whether two windows belong together.
 * @param a A window.
 * @param b Another one.
 * @param common See groups_build().
 * @return Non-zero if they do.
 */
static int related(const WinEntry *a, const WinEntry *b, int common)
{
    int known_a = a->picture && a->picture != common, known_b = b->picture && b->picture != common;

    if (a->app >= 0 || b->app >= 0) return a->app == b->app;
    if (known_a || known_b) return a->picture == b->picture;
    return a->owner && a->owner == b->owner;
}

void groups_build(Groups *g, const WinList *list, int on, int common)
{
    int i, k;

    g->windows = list->count;
    g->count = 0;
    for (i = 0; i < list->count; i++) {
        for (k = on ? 0 : g->count; k < g->count; k++) {
            if (related(&list->entry[g->first[k]], &list->entry[i], common)) break;
        }
        if (k == g->count) {
            g->first[k] = i;
            g->size[k] = 0;
            g->count++;
        }
        g->of[i] = k;
        g->size[k]++;
    }
}

int groups_collect(Groups *g, WinList *list)
{
    int i, k, place = 0, moved = 0;

    for (k = 0; k < g->count; k++) {
        g->first[k] = place;
        for (i = place; i < list->count; i++) {
            WinEntry e;
            int j;

            if (g->of[i] != k) continue;
            if (i > place) {
                /* those between move by one */
                e = list->entry[i];
                for (j = i; j > place; j--) {
                    list->entry[j] = list->entry[j - 1];
                    g->of[j] = g->of[j - 1];
                }
                list->entry[place] = e;
                g->of[place] = k;
                moved = 1;
            }
            place++;
        }
    }
    return moved;
}

int groups_find(const Groups *g, const WinList *list, const void *id)
{
    int i = winlist_find(list, id);

    return i < 0 || i >= g->windows ? -1 : g->of[i];
}
