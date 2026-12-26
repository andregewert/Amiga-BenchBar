/**
 * @file tray.c
 * @brief The symbols of other programs beside the clock (portable).
 */
#include <string.h>

#include "natsort.h"
#include "tray.h"

/**
 * @brief Test whether a symbol comes before another one.
 * @param t The symbols, for their order.
 * @param a The symbol.
 * @param b The other one.
 * @return Non-zero if it does.
 */
static int before(const Tray *t, const Symbol *a, const Symbol *b)
{
    int i = applets_find(&t->order, a->name), k = applets_find(&t->order, b->name);

    if (i >= 0 && k >= 0) return i < k;
    if (i >= 0 || k >= 0) return i >= 0;
    return natural_compare(a->name, b->name) < 0;
}

/**
 * @brief Put a symbol into its place; there has to be room.
 * @param t The symbols.
 * @param s The symbol.
 * @return Its place.
 */
static int insert(Tray *t, Symbol *s)
{
    int i = t->count++;

    for (; i > 0 && before(t, s, t->symbol[i - 1]); i--) t->symbol[i] = t->symbol[i - 1];
    t->symbol[i] = s;
    return i;
}

int tray_add(Tray *t, Symbol *s)
{
    int i;

    for (i = 0; i < t->count; i++) {
        if (!natural_compare(t->symbol[i]->name, s->name)) return TRAY_EXISTS;
    }
    return t->count >= TRAY_MAX ? TRAY_FULL : insert(t, s);
}

void tray_order(Tray *t, const AppletList *order)
{
    int i, count = t->count;

    t->order = *order;
    /* the places up to the one that is read are free again */
    for (i = t->count = 0; i < count; i++) insert(t, t->symbol[i]);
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

int tray_applet(const Tray *t, const char *name)
{
    int i;

    for (i = 0; i < t->count; i++) {
        if (applets_same(t->symbol[i]->name, name)) return i;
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
