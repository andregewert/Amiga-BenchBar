/**
 * @file desktop.c
 * @brief Parser of desktop files (portable).
 */
#include <string.h>

#include "desktop.h"

/**
 * @brief Convert a character to lower case (ISO-8859-1).
 * @param c The character.
 * @return The lower case letter, or the character itself.
 */
static int lower(int c)
{
    if ((c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7)) return c + 0x20;
    return c;
}

int latin1_icmp(const char *a, const char *b)
{
    const unsigned char *p = (const unsigned char *)a, *q = (const unsigned char *)b;

    while (*p && lower(*p) == lower(*q)) p++, q++;
    return lower(*p) - lower(*q);
}

/**
 * @brief Sort value of a character.
 * @param c The character.
 * @return The lower case letter without accent.
 */
static int plain(int c)
{
    /* 0xE0-0xFF */
    static const char base[] = "aaaaaaaceeeeiiiidnooooo/ouuuuypy";

    c = lower(c);
    if (c == 0xDF) return 's';
    return c >= 0xE0 ? base[c - 0xE0] : c;
}

int latin1_collate(const char *a, const char *b)
{
    const unsigned char *p = (const unsigned char *)a, *q = (const unsigned char *)b;

    while (*p && plain(*p) == plain(*q)) p++, q++;
    if (plain(*p) != plain(*q)) return plain(*p) - plain(*q);
    return latin1_icmp(a, b);
}

int desktop_has(const char *list, const char *item)
{
    size_t len = strlen(item);

    while (list && *list) {
        const char *end = strchr(list, ';');
        size_t n = end ? (size_t)(end - list) : strlen(list);

        if (n == len && !memcmp(list, item, n)) return 1;
        list = end ? end + 1 : NULL;
    }
    return 0;
}

/**
 * @brief Replace the escape sequences of a value in place.
 *
 * "\;" stays as it is, it belongs to the lists.
 *
 * @param s The value.
 */
static void unescape(char *s)
{
    char *d = s;

    while (*s) {
        if (*s == '\\' && s[1] && s[1] != ';') {
            s++;
            switch (*s) {
            case 's': *d++ = ' '; break;
            case 'n': *d++ = '\n'; break;
            case 't': *d++ = '\t'; break;
            case 'r': *d++ = '\r'; break;
            case '\\': *d++ = '\\'; break;
            default: *d++ = '\\'; *d++ = *s; break;
            }
            s++;
        } else {
            *d++ = *s++;
        }
    }
    *d = 0;
}

/**
 * @brief Cut blanks at both ends.
 * @param s The text, modified.
 * @return Its first character that is no blank.
 */
static char *trim(char *s)
{
    char *end;

    while (*s == ' ' || *s == '\t') s++;
    end = s + strlen(s);
    while (end > s && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r')) end--;
    *end = 0;
    return s;
}

/** The keys the parser knows. */
enum Key {
    K_TYPE, K_NAME, K_GENERIC, K_COMMENT, K_ICON, K_EXEC, K_TRYEXEC, K_PATH, K_CATEGORIES,
    K_WMCLASS, K_TITLE, K_LAUNCH, K_NODISPLAY, K_HIDDEN, K_TERMINAL, K_ONLYSHOW, K_NOTSHOW,
    K_QUICK, K_POSITION, K_COUNT
};

/** Names of the keys, in the order of enum Key. */
static const char *const key_names[K_COUNT] = {
    "Type", "Name", "GenericName", "Comment", "Icon", "Exec", "TryExec", "Path", "Categories",
    "StartupWMClass", "X-Amiga-WindowTitle", "X-Amiga-Launch", "NoDisplay", "Hidden",
    "Terminal", "OnlyShowIn", "NotShowIn", "X-Amiga-QuickLaunch",
    "X-Amiga-QuickLaunchPosition"
};

/**
 * @brief How well the language index of a key fits.
 * @param lang The index, NULL for the key without one.
 * @param langs The user's languages.
 * @param nlangs Their number.
 * @return The place in the user's languages, nlangs without index, -1 if
 *         it is another language.
 */
static int language_rank(const char *lang, const char *const *langs, int nlangs)
{
    int i;

    if (!lang) return nlangs;
    for (i = 0; i < nlangs; i++) {
        if (!latin1_icmp(lang, langs[i])) return i;
    }
    return -1;
}

/**
 * @brief Test a value for "true".
 * @param value The value or NULL.
 * @return Non-zero if it is true.
 */
static int is_true(const char *value)
{
    return value && !strcmp(value, "true");
}

/**
 * @brief Read a position in the quick launch area.
 * @param value The value or NULL.
 * @return A number from 1 to #QUICK_LAST, which also stands for no or a wrong
 *         value.
 */
static unsigned long position(const char *value)
{
    unsigned long n = 0;

    if (!value) return QUICK_LAST;
    for (; *value; value++) {
        if (*value < '0' || *value > '9') return QUICK_LAST;
        if (n < QUICK_LAST) n = n * 10 + *value - '0';
    }
    return n && n < QUICK_LAST ? n : QUICK_LAST;
}

DesktopError desktop_parse(char *text, const char *const *langs, int nlangs, DesktopFile *out)
{
    char *value[K_COUNT], *line, *next, *eq, *index, *end;
    int rank[K_COUNT], inside = 0, found = 0, k, r;

    memset(value, 0, sizeof value);
    memset(out, 0, sizeof *out);

    for (line = text; line; line = next) {
        if ((next = strchr(line, '\n'))) *next++ = 0;
        line = trim(line);
        if (!*line || *line == '#') continue;
        if (*line == '[') {
            inside = !strcmp(line, "[Desktop Entry]");
            found |= inside;
            continue;
        }
        if (!inside || !(eq = strchr(line, '='))) continue;
        *eq = 0;
        line = trim(line);
        if ((index = strchr(line, '['))) {
            *index++ = 0;
            if (!(end = strchr(index, ']'))) continue;
            *end = 0;
        }
        for (k = 0; k < K_COUNT && strcmp(line, key_names[k]); k++) ;
        if (k == K_COUNT) continue;
        /* only these can be translated */
        if (index && k != K_NAME && k != K_GENERIC && k != K_COMMENT && k != K_ICON) continue;
        r = language_rank(index, langs, nlangs);
        if (r < 0 || (value[k] && r > rank[k])) continue;
        value[k] = trim(eq + 1);
        rank[k] = r;
    }

    if (!found) return DESKTOP_NOGROUP;
    for (k = 0; k < K_COUNT; k++) {
        if (!value[k]) continue;
        unescape(value[k]);
        if (!*value[k]) value[k] = NULL;
    }
    if (!value[K_TYPE]) return DESKTOP_NOKEY;
    if (strcmp(value[K_TYPE], "Application") || is_true(value[K_HIDDEN])) return DESKTOP_IGNORE;
    if (!value[K_NAME] || !value[K_EXEC]) return DESKTOP_NOKEY;

    out->exec = value[K_EXEC];
    out->try_exec = value[K_TRYEXEC];
    out->app.name = value[K_NAME];
    out->app.generic_name = value[K_GENERIC];
    out->app.comment = value[K_COMMENT];
    out->app.icon = value[K_ICON];
    out->app.path = value[K_PATH];
    out->app.categories = value[K_CATEGORIES];
    out->app.task_name = value[K_WMCLASS];
    out->app.window_title = value[K_TITLE];
    if (is_true(value[K_NODISPLAY]) || desktop_has(value[K_NOTSHOW], "Amiga") ||
        (value[K_ONLYSHOW] && !desktop_has(value[K_ONLYSHOW], "Amiga")))
        out->app.flags |= APPF_NODISPLAY;
    if (is_true(value[K_QUICK])) out->app.quick = position(value[K_POSITION]);
    if (is_true(value[K_TERMINAL])) out->app.flags |= APPF_TERMINAL;
    if (value[K_LAUNCH]) {
        if (!latin1_icmp(value[K_LAUNCH], "Workbench")) out->app.flags |= APPF_WORKBENCH;
        else if (!latin1_icmp(value[K_LAUNCH], "Shell")) out->app.flags |= APPF_SHELL;
    }
    return DESKTOP_OK;
}

/** A buffer that notices when it is full. */
typedef struct Out {
    char *buf;  /**< the buffer */
    int size;   /**< its size */
    int len;    /**< characters written */
    int full;   /**< non-zero if something did not fit */
} Out;

/**
 * @brief Append a character; the text is always terminated.
 * @param o The buffer.
 * @param c The character.
 */
static void put(Out *o, int c)
{
    if (o->len + 1 >= o->size) {
        o->full = 1;
        return;
    }
    o->buf[o->len++] = c;
    o->buf[o->len] = 0;
}

/**
 * @brief Append an argument to an AmigaDOS command line, quoted if necessary.
 * @param o The buffer.
 * @param arg The argument.
 */
static void put_argument(Out *o, const char *arg)
{
    int quote = !*arg || strpbrk(arg, " \t\n\"*;|<>&()`$[]") != NULL;

    if (o->len) put(o, ' ');
    if (quote) put(o, '"');
    for (; *arg; arg++) {
        if (quote && (*arg == '"' || *arg == '*')) put(o, '*');
        if (quote && *arg == '\n') {
            put(o, '*');
            put(o, 'N');
        } else {
            put(o, *arg);
        }
    }
    if (quote) put(o, '"');
}

DesktopError desktop_exec(const char *exec, const char *name, char *program, char *command,
                          int size, int *nargs)
{
    char arg[512];
    Out cmd = { command, size, 0, 0 };
    int count = 0;

    *command = *program = 0;
    for (;;) {
        Out a = { arg, sizeof arg, 0, 0 };
        int quoted = 0, dropped = 0;

        while (*exec == ' ' || *exec == '\t') exec++;
        if (!*exec) break;
        *arg = 0;
        while (*exec && (quoted == 1 || (*exec != ' ' && *exec != '\t'))) {
            if (*exec == '"') {
                quoted = quoted == 1 ? 2 : 1;
            } else if (*exec == '\\' && quoted == 1 && exec[1] && strchr("\"`$\\", exec[1])) {
                put(&a, *++exec);
            } else if (*exec == '%') {
                const char *s;

                switch (*++exec) {
                case '%': put(&a, '%'); break;
                case 'c': for (s = name; *s; s++) put(&a, *s); break;
                case 'f': case 'F': case 'u': case 'U': case 'i': case 'k':
                case 'd': case 'D': case 'n': case 'N': case 'v': case 'm':
                    dropped = 1;
                    break;
                default: return DESKTOP_BADEXEC;
                }
            } else {
                put(&a, *exec);
            }
            exec++;
        }
        if (quoted == 1 || a.full) return DESKTOP_BADEXEC;
        if (dropped && !a.len) continue;    /* nothing left of "%f" */
        if (!count++) {
            if (!a.len || a.len >= size) return DESKTOP_BADEXEC;
            strcpy(program, arg);
        }
        put_argument(&cmd, arg);
    }
    *nargs = count - 1;
    return count && !cmd.full ? DESKTOP_OK : DESKTOP_BADEXEC;
}
