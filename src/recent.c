/**
 * @file recent.c
 * @brief List of the applications that were started last (portable).
 */
#include <string.h>

#include "recent.h"

int recent_add(Recent *r, const char *id)
{
    char copy[RECENT_ID];
    int i;

    if (!*id || strlen(id) >= RECENT_ID || strchr(id, '\n')) return 0;
    for (i = 0; i < r->count && strcmp(r->id[i], id); i++) ;
    if (i == 0 && r->count) return 0;
    if (i == r->count) {
        if (r->count < RECENT_MAX) r->count++;
        else i--;       /* the oldest one goes */
    }
    strcpy(copy, id);   /* id may be in the list itself */
    memmove(r->id[1], r->id[0], i * sizeof r->id[0]);
    strcpy(r->id[0], copy);
    return 1;
}

void recent_parse(Recent *r, const char *text)
{
    r->count = 0;
    while (*text && r->count < RECENT_MAX) {
        size_t len = strcspn(text, "\n");
        int i;

        if (len && len < RECENT_ID) {
            char *id = r->id[r->count];

            memcpy(id, text, len);
            id[len] = 0;
            for (i = 0; i < r->count && strcmp(r->id[i], id); i++) ;
            if (i == r->count) r->count++;
        }
        text += len;
        if (*text) text++;
    }
}

void recent_write(const Recent *r, char *text)
{
    int i;

    *text = 0;
    for (i = 0; i < r->count; i++) {
        strcpy(text, r->id[i]);
        text += strlen(text);
        *text++ = '\n';
        *text = 0;
    }
}

int recent_find(const Recent *r, const AppList *apps, short *index, int max)
{
    unsigned long a;
    int i, n = 0;

    for (i = 0; i < r->count && n < max; i++) {
        for (a = 0; a < apps->count && strcmp(apps->entry[a]->id, r->id[i]); a++) ;
        if (a < apps->count && !(apps->entry[a]->flags & APPF_NODISPLAY)) index[n++] = (short)a;
    }
    return n;
}
