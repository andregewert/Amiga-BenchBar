/**
 * @file settings.c
 * @brief The user's settings and their text format (portable).
 */
#include <stddef.h>

#include "settings.h"

/** Description of a key. */
typedef struct Key {
    const char *name;   /**< the name in lower case */
    size_t offset;      /**< place in Settings */
    int min;            /**< smallest number */
    int max;            /**< largest number, 0 for a switch */
} Key;

/** All keys. */
static const Key keys[] = {
    { "alwaysontop", offsetof(Settings, on_top), 0, 0 },
    { "interval",    offsetof(Settings, interval), INTERVAL_MIN, INTERVAL_MAX },
    { "buttonicons", offsetof(Settings, button_icons), 0, 0 },
    { "menuicons",   offsetof(Settings, menu_icons), 0, 0 },
    { "buttonwidth", offsetof(Settings, button_width), BUTTON_WIDTH_MIN, BUTTON_WIDTH_MAX }
};

void settings_defaults(Settings *s)
{
    s->on_top = 1;
    s->interval = 250;
    s->button_icons = 1;
    s->menu_icons = 1;
    s->button_width = 20;
}

/**
 * @brief Test for a space or tab, or the CR of a foreign text file.
 * @param c The character.
 * @return Non-zero if it is one.
 */
static int blank(char c)
{
    return c == ' ' || c == '\t' || c == '\r';
}

/**
 * @brief Compare a part of the text with a word, without case (ASCII).
 * @param from Start of the part.
 * @param to Its end.
 * @param word The word in lower case.
 * @return Non-zero if they are equal.
 */
static int same(const char *from, const char *to, const char *word)
{
    for (; from < to && *word; from++, word++) {
        if ((*from >= 'A' && *from <= 'Z' ? *from + 32 : *from) != *word) return 0;
    }
    return from == to && !*word;
}

/**
 * @brief Read a switch.
 * @param from Start of the value.
 * @param to Its end.
 * @param[out] value 1 or 0.
 * @return 0 if it is neither yes nor no.
 */
static int read_switch(const char *from, const char *to, int *value)
{
    static const char *const words[] = { "no", "yes", "false", "true", "off", "on", "0", "1" };
    int i;

    for (i = 0; i < 8; i++) {
        if (same(from, to, words[i])) {
            *value = i & 1;
            return 1;
        }
    }
    return 0;
}

/**
 * @brief Read a number and limit it.
 * @param from Start of the value.
 * @param to Its end.
 * @param key The key, for the limits.
 * @param[out] value The number.
 * @return 0 if it is no number.
 */
static int read_number(const char *from, const char *to, const Key *key, int *value)
{
    int n = 0;

    if (from == to) return 0;
    for (; from < to; from++) {
        if (*from < '0' || *from > '9') return 0;
        /* no overflow with many digits */
        if (n <= key->max) n = n * 10 + *from - '0';
    }
    *value = n < key->min ? key->min : n > key->max ? key->max : n;
    return 1;
}

void settings_parse(const char *text, Settings *s)
{
    while (*text) {
        const char *key = text, *end, *equals, *key_end, *value;
        size_t i;

        for (end = text; *end && *end != '\n'; end++) ;
        text = *end ? end + 1 : end;
        while (key < end && blank(*key)) key++;
        while (end > key && blank(end[-1])) end--;
        if (key == end || *key == '#' || *key == ';') continue;
        for (equals = key; equals < end && *equals != '='; equals++) ;
        if (equals == end) continue;
        for (key_end = equals; key_end > key && blank(key_end[-1]); key_end--) ;
        for (value = equals + 1; value < end && blank(*value); value++) ;

        for (i = 0; i < sizeof keys / sizeof *keys; i++) {
            int *field = (int *)((char *)s + keys[i].offset);

            if (!same(key, key_end, keys[i].name)) continue;
            if (keys[i].max) read_number(value, end, &keys[i], field);
            else read_switch(value, end, field);
        }
    }
}

int settings_interval(long ms)
{
    return ms < INTERVAL_MIN ? INTERVAL_MIN : ms > INTERVAL_MAX ? INTERVAL_MAX : (int)ms;
}
