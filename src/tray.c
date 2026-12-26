/**
 * @file tray.c
 * @brief The symbols of other programs beside the clock (portable).
 */
#include <string.h>

#include "natsort.h"
#include "tray.h"

int tray_add(Tray *t, Symbol *s)
{
    int i, place = 0;

    for (i = 0; i < t->count; i++) {
        int order = natural_compare(t->symbol[i]->name, s->name);

        if (!order) return TRAY_EXISTS;
        if (order < 0) place = i + 1;
    }
    if (t->count >= TRAY_MAX) return TRAY_FULL;
    for (i = t->count++; i > place; i--) t->symbol[i] = t->symbol[i - 1];
    t->symbol[place] = s;
    return place;
}

int tray_find(const Tray *t, unsigned long number)
{
    int i;

    for (i = 0; i < t->count; i++) {
        if (t->symbol[i]->number == number) return i;
    }
    return -1;
}

int tray_named(const Tray *t, const char *name)
{
    int i;

    for (i = 0; i < t->count; i++) {
        if (!strcmp(t->symbol[i]->name, name)) return i;
    }
    return -1;
}

Symbol *tray_remove(Tray *t, int i)
{
    Symbol *s = t->symbol[i];

    for (t->count--; i < t->count; i++) t->symbol[i] = t->symbol[i + 1];
    return s;
}

int symbol_push(Symbol *s, const SymbolEvent *e)
{
    if (s->event_count >= SYMBOL_EVENTS) return 0;
    s->event[s->event_count++] = *e;
    return 1;
}

int symbol_pop(Symbol *s, SymbolEvent *e)
{
    int i;

    if (!s->event_count) return 0;
    *e = s->event[0];
    s->event_count--;
    for (i = 0; i < s->event_count; i++) s->event[i] = s->event[i + 1];
    return 1;
}
