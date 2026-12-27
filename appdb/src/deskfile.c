/**
 * @file deskfile.c
 * @brief Changes single keys in the text of a desktop file (portable).
 */
#include <string.h>

#include "deskfile.h"
#include "desktop.h"

#define GROUP    "[Desktop Entry]"  /**< the group with the keys */
#define SUFFIX   ".desktop"         /**< end of the file names */
#define MAX_NAME 30                 /**< longest file name of the old file system */

/** A buffer that notices when it is full; always terminated. */
typedef struct Out {
    char *buf;  /**< the buffer */
    int size;   /**< its size */
    int len;    /**< characters written */
    int full;   /**< non-zero if something did not fit */
} Out;

/**
 * @brief Append characters.
 * @param o The buffer.
 * @param s The characters.
 * @param n Their number.
 */
static void put(Out *o, const char *s, size_t n)
{
    if (n >= (size_t)(o->size - o->len)) {
        n = o->size - o->len - 1;
        o->full = 1;
    }
    memcpy(o->buf + o->len, s, n);
    o->len += n;
    o->buf[o->len] = 0;
}

/** What a line of the file is. */
enum LineType {
    LINE_OTHER,     /**< blank, a comment or not understood */
    LINE_GROUP,     /**< the start of our group */
    LINE_FOREIGN,   /**< the start of another group */
    LINE_KEY        /**< a key with a value */
};

/** A line of the file. */
typedef struct Line {
    const char *start;          /**< its first character */
    const char *next;           /**< the next line, at the NUL after the last one */
    const char *value;          /**< #LINE_KEY: the value without blanks around it */
    int length;                 /**< #LINE_KEY: its length */
    char key[DESKFILE_KEY];     /**< #LINE_KEY: the key without language */
    char lang[DESKFILE_KEY];    /**< #LINE_KEY: the language or "" */
} Line;

/**
 * @brief Test for a blank.
 * @param c The character.
 * @return Non-zero for space, tabulator and carriage return.
 */
static int blank(int c)
{
    return c == ' ' || c == '\t' || c == '\r';
}

/**
 * @brief Copy a part of a line without the blanks around it.
 * @param out The buffer, #DESKFILE_KEY bytes.
 * @param s The first character.
 * @param end The character after the last one.
 * @return 0 if it does not fit.
 */
static int copy_part(char *out, const char *s, const char *end)
{
    while (s < end && blank(*s)) s++;
    while (end > s && blank(end[-1])) end--;
    if (end - s >= DESKFILE_KEY) return 0;
    memcpy(out, s, end - s);
    out[end - s] = 0;
    return 1;
}

/**
 * @brief Take a line apart, by the rules of desktop_parse().
 * @param s Its first character.
 * @param[out] l The line.
 * @return What it is, an enum LineType.
 */
static int read_line(const char *s, Line *l)
{
    const char *end = strchr(s, '\n'), *eq, *index, *close;

    l->start = s;
    if (!end) end = s + strlen(s);
    l->next = *end ? end + 1 : end;
    while (s < end && blank(*s)) s++;
    while (end > s && blank(end[-1])) end--;
    if (s == end || *s == '#') return LINE_OTHER;
    if (*s == '[')
        return end - s == sizeof GROUP - 1 && !memcmp(s, GROUP, sizeof GROUP - 1)
               ? LINE_GROUP : LINE_FOREIGN;
    if (!(eq = memchr(s, '=', end - s))) return LINE_OTHER;
    l->lang[0] = 0;
    if ((index = memchr(s, '[', eq - s))) {
        if (!(close = memchr(index, ']', eq - index)) || close == index + 1 ||
            close - index > DESKFILE_KEY)
            return LINE_OTHER;
        memcpy(l->lang, index + 1, close - index - 1);
        l->lang[close - index - 1] = 0;
    }
    if (!copy_part(l->key, s, index ? index : eq)) return LINE_OTHER;
    for (s = eq + 1; s < end && blank(*s); s++) ;
    l->value = s;
    l->length = end - s;
    return LINE_KEY;
}

/**
 * @brief Test whether a line has a certain key.
 * @param l The line, a #LINE_KEY.
 * @param key The key, with language if it has one.
 * @return Non-zero if it does.
 */
static int is_key(const Line *l, const char *key)
{
    const char *index = strchr(key, '[');
    char lang[DESKFILE_KEY];
    size_t n = index ? (size_t)(index - key) : strlen(key), m;

    if (strlen(l->key) != n || memcmp(l->key, key, n)) return 0;
    if (!index) return !l->lang[0];
    m = strlen(index + 1);
    if (!m || m > sizeof lang) return 0;
    memcpy(lang, index + 1, m - 1);
    lang[m - 1] = 0;
    return !latin1_icmp(l->lang, lang);
}

void deskfile_key(const char *text, const char *key, const char *const *langs, int nlangs,
                  char *full)
{
    Line l;
    int inside = 0, best = nlangs, i;

    strcpy(full, key);
    for (; *text; text = l.next) {
        int type = read_line(text, &l);

        if (type == LINE_GROUP || type == LINE_FOREIGN) inside = type == LINE_GROUP;
        if (!inside || type != LINE_KEY || !l.lang[0] || strcmp(l.key, key)) continue;
        for (i = 0; i < best && latin1_icmp(l.lang, langs[i]); i++) ;
        if (i == best || strlen(key) + strlen(l.lang) + 3 > DESKFILE_KEY) continue;
        best = i;
        strcpy(full, key);
        strcat(full, "[");
        strcat(full, l.lang);
        strcat(full, "]");
    }
}

int deskfile_get(const char *text, const char *key, char *out, int size)
{
    Line l;
    Out o = { out, size, 0, 0 };
    int inside = 0, found = 0;

    *out = 0;
    for (; *text; text = l.next) {
        int type = read_line(text, &l), i;

        if (type == LINE_GROUP || type == LINE_FOREIGN) inside = type == LINE_GROUP;
        if (!inside || type != LINE_KEY || !is_key(&l, key)) continue;
        found = 1;
        o.len = 0;
        *out = 0;
        for (i = 0; i < l.length; i++) {
            static const char codes[] = "sntr\\", chars[] = " \n\t\r\\";
            const char *c = NULL;

            if (l.value[i] == '\\' && i + 1 < l.length) c = strchr(codes, l.value[i + 1]);
            if (c) i++;
            put(&o, c ? &chars[c - codes] : &l.value[i], 1);
        }
    }
    return found;
}

/**
 * @brief Append the line of a key.
 * @param o The buffer.
 * @param key The key.
 * @param value The value; blanks at its start and control characters get
 *              escape sequences.
 * @param crlf Whether the lines of the file end with CR and LF.
 */
static void put_line(Out *o, const char *key, const char *value, int crlf)
{
    const char *s;

    put(o, key, strlen(key));
    put(o, "=", 1);
    for (s = value; *s; s++) {
        /* a blank at one of the ends would be cut */
        if (*s == ' ' && (s == value || !s[1])) put(o, "\\s", 2);
        else if (*s == '\n') put(o, "\\n", 2);
        else if (*s == '\t') put(o, "\\t", 2);
        else if (*s == '\r') put(o, "\\r", 2);
        /* "\;" belongs to the lists and is no escape sequence here */
        else if (*s == '\\' && s[1] != ';') put(o, "\\\\", 2);
        else put(o, s, 1);
    }
    put(o, "\r\n" + !crlf, 1 + crlf);
}

int deskfile_set(const char *text, const char *key, const char *value, char *out, int size)
{
    const char *s, *last = NULL, *end = NULL;
    Out o = { out, size, 0, 0 };
    Line l;
    int inside = 0, crlf = strstr(text, "\r\n") != NULL;

    *out = 0;
    if (value && !*value) value = NULL;
    /* the last line with this key, and the end of the last line in the first group */
    for (s = text; *s; s = l.next) {
        int type = read_line(s, &l);

        if (type == LINE_FOREIGN || (type == LINE_GROUP && end)) inside = type == LINE_GROUP ? 2 : 0;
        else if (type == LINE_GROUP) inside = 1;
        if (inside == 1 && (type == LINE_GROUP || type == LINE_KEY)) end = l.next;
        if (inside && type == LINE_KEY && is_key(&l, key)) last = s;
    }
    inside = 0;
    for (s = text; *s; s = l.next) {
        int type = read_line(s, &l);

        if (type == LINE_GROUP || type == LINE_FOREIGN) inside = type == LINE_GROUP;
        if (inside && type == LINE_KEY && is_key(&l, key)) {
            if (s == last && value) put_line(&o, key, value, crlf);
        } else {
            put(&o, l.start, l.next - l.start);
        }
        if (value && !last && l.next == end) {
            if (end[-1] != '\n') put(&o, "\r\n" + !crlf, 1 + crlf);
            put_line(&o, key, value, crlf);
        }
    }
    if (value && !end) {
        if (o.len && out[o.len - 1] != '\n') put(&o, "\r\n" + !crlf, 1 + crlf);
        put(&o, GROUP, sizeof GROUP - 1);
        put(&o, "\r\n" + !crlf, 1 + crlf);
        put_line(&o, key, value, crlf);
    }
    return !o.full;
}

/** Names of the main categories; the first one of each is written. */
static const struct {
    const char *name;   /**< the category */
    int category;       /**< its enum MainCategory */
} mains[] = {
    { "Utility", MAIN_UTILITY }, { "Development", MAIN_DEVELOPMENT },
    { "Education", MAIN_EDUCATION }, { "Game", MAIN_GAME }, { "Graphics", MAIN_GRAPHICS },
    { "Network", MAIN_NETWORK }, { "Office", MAIN_OFFICE }, { "Science", MAIN_SCIENCE },
    { "AudioVideo", MAIN_MEDIA }, { "Audio", MAIN_MEDIA }, { "Video", MAIN_MEDIA },
    { "System", MAIN_SYSTEM }, { "Settings", MAIN_SETTINGS }
};

/**
 * @brief Main category with a certain name.
 * @param name The name, not terminated.
 * @param n Its length.
 * @return An enum MainCategory, #MAIN_OTHER for every other name.
 */
static int find_main(const char *name, size_t n)
{
    size_t i;

    for (i = 0; i < sizeof mains / sizeof *mains; i++) {
        if (strlen(mains[i].name) == n && !memcmp(mains[i].name, name, n)) return mains[i].category;
    }
    return MAIN_OTHER;
}

/** Other names for them, as in the English start menu. */
static const struct {
    const char *name;   /**< the name */
    int category;       /**< its enum MainCategory */
} aliases[] = {
    { "Accessories", MAIN_UTILITY }, { "Games", MAIN_GAME }, { "Internet", MAIN_NETWORK },
    { "Sound", MAIN_MEDIA }, { "Sound & Video", MAIN_MEDIA }, { "Preferences", MAIN_SETTINGS },
    { "Other", MAIN_OTHER }
};

int deskfile_find_category(const char *name)
{
    size_t i;

    for (i = 0; i < sizeof mains / sizeof *mains; i++) {
        if (!latin1_icmp(mains[i].name, name)) return mains[i].category;
    }
    for (i = 0; i < sizeof aliases / sizeof *aliases; i++) {
        if (!latin1_icmp(aliases[i].name, name)) return aliases[i].category;
    }
    return -1;
}

const char *deskfile_category_name(int category)
{
    size_t i;

    for (i = 0; i < sizeof mains / sizeof *mains; i++) {
        if (mains[i].category == category) return mains[i].name;
    }
    return "Other";
}

int deskfile_make(const char *name, const char *path, int category, int project, char *out,
                  char *spare, int size)
{
    static const char start[] = GROUP "\nType=Application\n";
    char categories[32], exec[512];

    if ((int)sizeof start > size || !deskfile_quote(path, exec, sizeof exec)) return 0;
    deskfile_set_category("", category, categories, sizeof categories);
    strcpy(spare, start);
    return deskfile_set(spare, "Name", name, out, size) && deskfile_set(out, "Exec", exec, spare, size) &&
           deskfile_set(spare, "TryExec", path, out, size) &&
           deskfile_set(out, "Categories", categories, spare, size) &&
           deskfile_set(spare, "X-Amiga-Launch", project ? "Workbench" : NULL, out, size);
}

int deskfile_category(const char *categories)
{
    while (*categories) {
        size_t n = strcspn(categories, ";");
        int c = find_main(categories, n);

        if (c != MAIN_OTHER) return c;
        categories += n;
        if (*categories) categories++;
    }
    return MAIN_OTHER;
}

int deskfile_set_category(const char *categories, int category, char *out, int size)
{
    Out o = { out, size, 0, 0 };
    size_t i;

    *out = 0;
    for (i = 0; i < sizeof mains / sizeof *mains; i++) {
        if (mains[i].category != category) continue;
        put(&o, mains[i].name, strlen(mains[i].name));
        put(&o, ";", 1);
        break;
    }
    while (*categories) {
        size_t n = strcspn(categories, ";");

        if (n && find_main(categories, n) == MAIN_OTHER) {
            put(&o, categories, n);
            put(&o, ";", 1);
        }
        categories += n;
        if (*categories) categories++;
    }
    return !o.full;
}

int deskfile_quote(const char *path, char *out, int size)
{
    Out o = { out, size, 0, 0 };
    int quote = strpbrk(path, " \t\n\"'\\><~|&;$*?#()`") != NULL;

    *out = 0;
    if (quote) put(&o, "\"", 1);
    for (; *path; path++) {
        if (strchr("\"`$\\", *path)) put(&o, "\\", 1);
        if (*path == '%') put(&o, "%", 1);
        put(&o, path, 1);
    }
    if (quote) put(&o, "\"", 1);
    return !o.full;
}

void deskfile_name(const char *name, int number, char *out)
{
    Out o = { out, MAX_NAME + 1 - (int)sizeof SUFFIX + 1, 0, 0 };
    char digits[4];
    int n = 0;

    *out = 0;
    if (number > 0) {
        char *d = digits + sizeof digits;

        for (; number && n < 3; number /= 10, n++) *--d = '0' + number % 10;
        *--d = '-';
        n++;
        memmove(digits, d, n);
        o.size -= n;
    }
    for (; *name; name++) {
        unsigned char c = *name;

        if (c < 0x20 || (c >= 0x7F && c < 0xA1) || strchr(":/#?()|~[]%*'\"`;<>\\", c)) continue;
        if (c == ' ' && !o.len) continue;
        put(&o, name, 1);
    }
    while (o.len && out[o.len - 1] == ' ') out[--o.len] = 0;
    if (!o.len) put(&o, "Program", 7);
    o.size = MAX_NAME + 1;
    put(&o, digits, n);
    put(&o, SUFFIX, sizeof SUFFIX - 1);
}
