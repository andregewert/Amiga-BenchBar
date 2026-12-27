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

/**
 * @brief Test whether a character belongs to a word.
 * @param c The character.
 * @return Non-zero for letters and digits.
 */
static int in_word(int c)
{
    c = plain(c);
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || (c & 0x80);
}

/**
 * @brief Look for a word in a name.
 * @param word The word, ends with a space or NUL.
 * @param name The name.
 * @return An enum SearchRank.
 */
static int find_word(const char *word, const char *name)
{
    int best = RANK_NONE, i, k;

    for (i = 0; name[i]; i++) {
        for (k = 0; word[k] && word[k] != ' ' && name[i + k] && plain(word[k]) == plain(name[i + k]); k++) ;
        if (word[k] && word[k] != ' ') continue;
        if (i == 0) return RANK_START;
        if (!in_word(name[i - 1])) return RANK_WORD;
        best = RANK_INSIDE;
    }
    return best;
}

/**
 * @brief Compare something with the text of a search.
 * @param text The text.
 * @param name The name.
 * @param more Other texts, which may be NULL.
 * @param count Their number.
 * @return An enum SearchRank.
 */
static int rank_of(const char *text, const char *name, const char *const *more, int count)
{
    int worst = RANK_START, rank, i;

    while (*text) {
        if (*text == ' ') {
            text++;
            continue;
        }
        rank = find_word(text, name);
        for (i = 0; i < count && rank == RANK_NONE; i++) {
            if (more[i] && find_word(text, more[i]) != RANK_NONE) rank = RANK_OTHER;
        }
        if (rank == RANK_NONE) return rank;
        if (rank > worst) worst = rank;
        while (*text && *text != ' ') text++;
    }
    return worst;
}

int startmenu_rank(const char *text, const char *name)
{
    return rank_of(text, name, NULL, 0);
}

int startmenu_search(const AppList *apps, const char *text, short *index, int max)
{
    int end[RANK_NONE] = { 0 };     /* where the places of each rank end */
    unsigned long i;
    int rank, k;

    for (i = 0; i < apps->count && end[RANK_NONE - 1] < max; i++) {
        const AppEntry *e = &apps->entry[i];
        const char *more[3], *p;

        if (e->flags & APPF_NODISPLAY) continue;
        more[0] = e->generic_name;
        more[1] = e->comment;
        more[2] = e->program;
        for (p = e->program; p && *p; p++) {
            if (*p == ':' || *p == '/') more[2] = p + 1;
        }
        rank = rank_of(text, e->name, more, 3);
        if (rank == RANK_NONE) continue;
        for (k = end[RANK_NONE - 1]; k > end[rank]; k--) index[k] = index[k - 1];
        index[k] = (short)i;
        for (; rank < RANK_NONE; rank++) end[rank]++;
    }
    return end[RANK_NONE - 1];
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
