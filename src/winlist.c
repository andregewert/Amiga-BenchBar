/**
 * @file winlist.c
 * @brief The windows shown on the bar, in a stable order (portable).
 */
#include <string.h>

#include "winlist.h"

/**
 * @brief Find a window in a snapshot.
 * @param snap The snapshot.
 * @param count Its number of entries.
 * @param id The window's identity.
 * @return The entry or NULL.
 */
static const WinEntry *snap_find(const WinEntry *snap, int count, const void *id)
{
    int i;

    for (i = 0; i < count; i++) {
        if (snap[i].id == id) return &snap[i];
    }
    return NULL;
}

int winlist_find(const WinList *list, const void *id)
{
    int i;

    for (i = 0; i < list->count; i++) {
        if (list->entry[i].id == id) return i;
    }
    return -1;
}

int winlist_together(const WinList *list)
{
    int i, best = -1;

    for (i = 0; i < list->count; i++) {
        const WinEntry *e = &list->entry[i];

        if (e->hidden && e->together && (best < 0 || e->together < list->entry[best].together))
            best = i;
    }
    return best;
}

int winlist_update(WinList *list, const WinEntry *snap, int count)
{
    int changed = 0, i, keep = 0;

    for (i = 0; i < list->count; i++) {
        WinEntry *e = &list->entry[i];
        const WinEntry *s = snap_find(snap, count, e->id);

        if (s && e->hidden && !s->hidden) e->ours = e->together = 0;
        if (!s || (s->hidden && !e->ours)) {
            changed = 1;
            continue;
        }
        if (strcmp(e->title, s->title) != 0) {
            strcpy(e->title, s->title);
            e->app = WIN_APP_UNKNOWN;
            changed = 1;
        }
        if (e->hidden != s->hidden) {
            e->hidden = s->hidden;
            changed = 1;
        }
        e->layer = s->layer;
        if (keep != i) list->entry[keep] = *e;
        keep++;
    }
    list->count = keep;

    for (i = 0; i < count && list->count < WINLIST_MAX; i++) {
        if (snap[i].hidden || winlist_find(list, snap[i].id) >= 0) continue;
        list->entry[list->count] = snap[i];
        list->entry[list->count].ours = 0;
        list->entry[list->count].together = 0;
        list->entry[list->count].urgent = 0;
        list->entry[list->count].app = WIN_APP_UNKNOWN;
        list->entry[list->count].picture = 0;
        list->entry[list->count].owner = NULL;
        list->count++;
        changed = 1;
    }
    return changed;
}

int winlist_next(const WinList *list, const void *id, int step)
{
    int n = list->count, i = winlist_find(list, id), k;

    if (i < 0) i = step > 0 ? n - 1 : 0;
    for (k = 0; k < n; k++) {
        i = (i + step + n) % n;
        if (!list->entry[i].hidden) return i;
    }
    return -1;
}
