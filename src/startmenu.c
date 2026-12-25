/**
 * @file startmenu.c
 * @brief Content of the start menu: categories, applications, scrolling (portable).
 */
#include <string.h>

#include "startmenu.h"

/** Names of the categories in desktop files; Audio and Video count as AudioVideo. */
static const struct {
    const char *name;   /**< the category */
    int category;       /**< the submenu */
} known[] = {
    { "Utility", CAT_UTILITY }, { "Development", CAT_DEVELOPMENT },
    { "Education", CAT_EDUCATION }, { "Game", CAT_GAME }, { "Graphics", CAT_GRAPHICS },
    { "Network", CAT_NETWORK }, { "Office", CAT_OFFICE }, { "Science", CAT_SCIENCE },
    { "AudioVideo", CAT_MEDIA }, { "Audio", CAT_MEDIA }, { "Video", CAT_MEDIA },
    { "System", CAT_SYSTEM }, { "Settings", CAT_SETTINGS }
};

int startmenu_category(const char *categories)
{
    while (categories && *categories) {
        const char *end = strchr(categories, ';');
        size_t len = end ? (size_t)(end - categories) : strlen(categories), i;

        for (i = 0; i < sizeof known / sizeof known[0]; i++) {
            if (strlen(known[i].name) == len && !memcmp(known[i].name, categories, len))
                return known[i].category;
        }
        categories = end ? end + 1 : NULL;
    }
    return CAT_OTHER;
}

int startmenu_categories(const AppList *apps, int *cats)
{
    int c, n = 0;
    short one;

    for (c = 0; c < CAT_COUNT; c++) {
        if (startmenu_apps(apps, c, &one, 1)) cats[n++] = c;
    }
    return n;
}

int startmenu_apps(const AppList *apps, int category, short *index, int max)
{
    unsigned long i;
    int n = 0;

    for (i = 0; i < apps->count && n < max; i++) {
        const AppEntry *e = &apps->entry[i];

        if (!(e->flags & APPF_NODISPLAY) && startmenu_category(e->categories) == category)
            index[n++] = (short)i;
    }
    return n;
}

int startmenu_quick(const AppList *apps, short *index, int max)
{
    unsigned long i;
    int n = 0;

    for (i = 0; i < apps->count; i++) {
        unsigned long place = apps->entry[i].quick;

        if (!place || place > (unsigned long)max) continue;
        index[place - 1] = (short)i;
        n++;    /* there are no gaps, so this is the largest place, too */
    }
    return n;
}

/**
 * @brief Reduce a character to its lower case letter without accent.
 * @param c The character (ISO-8859-1).
 * @return The letter, or the character itself.
 */
static int plain(int c)
{
    /* 0xE0-0xFF */
    static const char base[] = "aaaaaaaceeeeiiiidnooooo/ouuuuypy";

    c &= 0xFF;
    if (c == 0xDF) return 's';
    if ((c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7)) c += 0x20;
    return c >= 0xE0 ? base[c - 0xE0] : c;
}

int startmenu_starts(const char *name, int letter)
{
    return *name && letter && plain(*name) == plain(letter);
}

void menuview_init(MenuView *v, int count, int max_rows)
{
    v->count = count;
    v->rows = count < max_rows ? count : max_rows;
    v->top = 0;
}

int menuview_item(const MenuView *v, int row)
{
    if (row < 0 || row >= v->rows) return ITEM_NONE;
    if (v->rows == v->count) return row;
    if (row == 0) return ITEM_UP;
    if (row == v->rows - 1) return ITEM_DOWN;
    return v->top + row - 1;
}

int menuview_scroll(MenuView *v, int arrow)
{
    if (v->rows == v->count) return 0;
    if (arrow == ITEM_UP && v->top > 0) v->top--;
    else if (arrow == ITEM_DOWN && v->top < v->count - (v->rows - 2)) v->top++;
    else return 0;
    return 1;
}

int menuview_show(MenuView *v, int item)
{
    int changed = 0;

    if (v->rows == v->count || item < 0 || item >= v->count) return 0;
    while (item < v->top) changed |= menuview_scroll(v, ITEM_UP);
    while (item >= v->top + v->rows - 2) changed |= menuview_scroll(v, ITEM_DOWN);
    return changed;
}
