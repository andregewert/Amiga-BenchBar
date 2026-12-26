/**
 * @file settings.c
 * @brief The user's settings and their text format (portable).
 */
#include <stddef.h>
#include <string.h>

#include "settings.h"

#define TEXT   (-1) /**< Key.min: the value is a text */
#define CHOICE (-2) /**< Key.min: the value is one of some words */

/** Description of a key. */
typedef struct Key {
    const char *name;   /**< the name */
    size_t offset;      /**< place in Settings */
    int min;            /**< smallest number, #TEXT or #CHOICE */
    int max;            /**< largest number, 0 for a switch, size of a text, number of words */
    const char *const *words;   /**< the words of a #CHOICE, else NULL */
} Key;

/** The words for enum ButtonContent. */
static const char *const content_words[CONTENT_COUNT] = { "both", "icons", "text" };

/** The words for enum BarPosition. */
static const char *const position_words[POSITION_COUNT] = { "left", "center", "right" };

/** All keys. */
static const Key keys[] = {
    { "AlwaysOnTop", offsetof(Settings, on_top), 0, 0, NULL },
    { "Interval",    offsetof(Settings, interval), INTERVAL_MIN, INTERVAL_MAX, NULL },
    { "ButtonContent", offsetof(Settings, button_content), CHOICE, CONTENT_COUNT, content_words },
    { "MenuIcons",   offsetof(Settings, menu_icons), 0, 0, NULL },
    { "ButtonWidth", offsetof(Settings, button_width), BUTTON_WIDTH_MIN, BUTTON_WIDTH_MAX, NULL },
    { "Clock",       offsetof(Settings, clock), 0, 0, NULL },
    { "ClockDate",   offsetof(Settings, clock_date), 0, 0, NULL },
    { "MenuKey",     offsetof(Settings, menu_key), TEXT, HOTKEY_SIZE, NULL },
    { "Hints",       offsetof(Settings, hints), 0, 0, NULL },
    { "RecentApps",  offsetof(Settings, recent), 0, 0, NULL },
    { "RecentCount", offsetof(Settings, recent_count), RECENT_COUNT_MIN, RECENT_COUNT_MAX, NULL },
    { "WindowKey",   offsetof(Settings, window_key), TEXT, HOTKEY_SIZE, NULL },
    { "QuickLaunch", offsetof(Settings, quick), 0, 0, NULL },
    { "AutoHide",    offsetof(Settings, auto_hide), 0, 0, NULL },
    { "Font",        offsetof(Settings, font), TEXT, FONT_SIZE, NULL },
    { "Symbols",     offsetof(Settings, symbols), 0, 0, NULL },
    { "Attention",   offsetof(Settings, attention), 0, 0, NULL },
    { "BarWidth",    offsetof(Settings, bar_width), BAR_WIDTH_MIN, BAR_WIDTH_MAX, NULL },
    { "BarPosition", offsetof(Settings, bar_position), CHOICE, POSITION_COUNT, position_words },
    { "Theme",       offsetof(Settings, theme), TEXT, THEME_SIZE, NULL }
};

void settings_defaults(Settings *s)
{
    s->on_top = 1;
    s->auto_hide = 0;
    s->interval = 250;
    s->button_content = CONTENT_BOTH;
    s->bar_width = 100;
    s->bar_position = POSITION_LEFT;
    s->menu_icons = 1;
    s->button_width = 20;
    s->clock = 1;
    s->clock_date = 0;
    s->hints = 1;
    s->quick = 1;
    s->symbols = 1;
    s->attention = 1;
    s->recent = 1;
    s->recent_count = 5;
    strcpy(s->menu_key, "ctrl esc");
    strcpy(s->window_key, "ctrl tab");
    s->font[0] = 0;
    s->theme[0] = 0;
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
 * @brief Convert a letter to lower case (ASCII).
 * @param c The character.
 * @return The converted character.
 */
static int lower(char c)
{
    return c >= 'A' && c <= 'Z' ? c + 32 : c;
}

/**
 * @brief Compare a part of the text with a word, without case (ASCII).
 * @param from Start of the part.
 * @param to Its end.
 * @param word The word.
 * @return Non-zero if they are equal.
 */
static int same(const char *from, const char *to, const char *word)
{
    for (; from < to && *word; from++, word++) {
        if (lower(*from) != lower(*word)) return 0;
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

/**
 * @brief Read one of the words of a key.
 * @param from Start of the value.
 * @param to Its end.
 * @param key The key.
 * @param[out] value The place of the word; stays if it is none of them.
 */
static void read_choice(const char *from, const char *to, const Key *key, int *value)
{
    int i, on;

    for (i = 0; i < key->max; i++) {
        if (same(from, to, key->words[i])) *value = i;
    }
    /* ButtonIcons was a switch */
    if (key->words == content_words && read_switch(from, to, &on))
        *value = on ? CONTENT_BOTH : CONTENT_TEXT;
}

/** A line of the file with a key and a value. */
typedef struct Line {
    const Key *key;         /**< the key */
    const char *value;      /**< start of the value */
    const char *value_end;  /**< end of the value */
} Line;

/**
 * @brief Take a line of the text apart.
 * @param text Start of the line.
 * @param[out] line The parts, if it has a known key; else Line.key is NULL.
 * @return The end of the line, at the newline or NUL.
 */
static const char *read_line(const char *text, Line *line)
{
    const char *key = text, *end, *next, *equals, *key_end;
    size_t i;

    line->key = NULL;
    for (end = text; *end && *end != '\n'; end++) ;
    next = end;
    while (key < end && blank(*key)) key++;
    while (end > key && blank(end[-1])) end--;
    if (key == end || *key == '#' || *key == ';') return next;
    for (equals = key; equals < end && *equals != '='; equals++) ;
    if (equals == end) return next;
    for (key_end = equals; key_end > key && blank(key_end[-1]); key_end--) ;
    for (line->value = equals + 1; line->value < end && blank(*line->value); line->value++) ;
    line->value_end = end;
    for (i = 0; i < sizeof keys / sizeof *keys; i++) {
        if (same(key, key_end, keys[i].name)) line->key = &keys[i];
        /* its name in older files */
        if (keys[i].words == content_words && same(key, key_end, "ButtonIcons"))
            line->key = &keys[i];
    }
    return next;
}

void settings_parse(const char *text, Settings *s)
{
    Line line;

    while (*text) {
        text = read_line(text, &line);
        if (*text) text++;
        if (line.key) {
            char *place = (char *)s + line.key->offset;
            int *field = (int *)place;
            int len = line.value_end - line.value;

            if (line.key->min == TEXT) {
                if (len < line.key->max) {
                    memcpy(place, line.value, len);
                    place[len] = 0;
                }
            } else if (line.key->min == CHOICE) {
                read_choice(line.value, line.value_end, line.key, field);
            } else if (line.key->max) read_number(line.value, line.value_end, line.key, field);
            else read_switch(line.value, line.value_end, field);
        }
    }
}

/** Text that is being written. */
typedef struct Output {
    char *text;     /**< the buffer */
    int size;       /**< its size */
    int len;        /**< characters written so far, may exceed the size */
} Output;

/**
 * @brief Append a part of a text.
 * @param o The output.
 * @param from Start of the part.
 * @param to Its end, or NULL if it ends with NUL.
 */
static void append(Output *o, const char *from, const char *to)
{
    for (; to ? from < to : *from != 0; from++) {
        if (o->len < o->size) o->text[o->len] = *from;
        o->len++;
    }
}

/**
 * @brief Append "Key=Value".
 * @param o The output.
 * @param key The key.
 * @param s The settings.
 */
static void append_setting(Output *o, const Key *key, const Settings *s)
{
    const char *place = (const char *)s + key->offset;
    int n;
    char digits[12], *d = digits + sizeof digits - 1;

    append(o, key->name, NULL);
    append(o, "=", NULL);
    if (key->min == TEXT) {
        append(o, place, NULL);
        return;
    }
    n = *(const int *)place;
    if (key->min == CHOICE) {
        append(o, key->words[n >= 0 && n < key->max ? n : 0], NULL);
        return;
    }
    if (!key->max) {
        append(o, n ? "yes" : "no", NULL);
        return;
    }
    if (n < key->min) n = key->min;
    if (n > key->max) n = key->max;
    *d = 0;
    do *--d = '0' + n % 10; while (n /= 10);
    append(o, d, NULL);
}

int settings_write(const char *old, const Settings *s, char *out, int size)
{
    int done[sizeof keys / sizeof *keys] = { 0 };
    Output o;
    Line line;
    size_t i;

    o.text = out;
    o.size = size;
    o.len = 0;
    while (*old) {
        const char *start = old;

        old = read_line(old, &line);
        if (line.key) {
            append_setting(&o, line.key, s);
            done[line.key - keys] = 1;
        } else {
            append(&o, start, old);
        }
        append(&o, "\n", NULL);
        if (*old) old++;
    }
    for (i = 0; i < sizeof keys / sizeof *keys; i++) {
        if (done[i]) continue;
        append_setting(&o, &keys[i], s);
        append(&o, "\n", NULL);
    }
    if (o.len >= size) return 0;
    out[o.len] = 0;
    return 1;
}

int settings_font(const char *font, char *name, int size)
{
    const char *slash = strrchr(font, '/'), *d;
    int len = slash ? (int)(slash - font) : 0, height = 0;

    if (!len || !slash[1]) return 0;
    for (d = slash + 1; *d; d++) {
        if (*d < '0' || *d > '9') return 0;
        if (height <= FONT_MAX) height = height * 10 + *d - '0';
    }
    if (len >= 5 && same(slash - 5, slash, ".font")) len -= 5;
    if (!len || len + 6 > size) return 0;
    memcpy(name, font, len);
    strcpy(name + len, ".font");
    return height < FONT_MIN ? FONT_MIN : height > FONT_MAX ? FONT_MAX : height;
}

int settings_interval(long ms)
{
    return ms < INTERVAL_MIN ? INTERVAL_MIN : ms > INTERVAL_MAX ? INTERVAL_MAX : (int)ms;
}
