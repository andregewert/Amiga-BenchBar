/**
 * @file known.c
 * @brief The list of known programs: its lines and the names in it (portable).
 */
#include <stddef.h>
#include <string.h>

#include "deskfile.h"
#include "known.h"

/**
 * @brief Take the next field out of a line, without blanks around it.
 * @param[in,out] line The rest of the line; NULL after the last field.
 * @return The field, "" if there is none.
 */
static char *next_field(char **line)
{
    char *field = *line, *end;

    if (!field) return "";
    if ((end = strchr(field, ';'))) {
        *end = 0;
        *line = end + 1;
    } else {
        *line = NULL;
        end = field + strlen(field);
    }
    while (*field && strchr(" \t\r", *field)) field++;
    while (end > field && strchr(" \t\r", end[-1])) *--end = 0;
    return field;
}

int known_parse(char *line, Known *out)
{
    const char *category, *p;

    if (!line[strspn(line, " \t\r")] || line[strspn(line, " \t\r")] == ';') return KNOWN_BLANK;
    out->pattern = next_field(&line);
    category = next_field(&line);
    out->name = next_field(&line);
    if (line || strchr(out->pattern, ':') || strlen(out->name) >= KNOWN_NAME) return KNOWN_FAULTY;
    out->depth = 0;
    for (p = out->pattern; *p; p++) out->depth += *p == '/';
    if (!strcmp(category, "-")) {
        out->category = KNOWN_IGNORE;
        return KNOWN_OK;
    }
    out->category = deskfile_find_category(category);
    return out->category < 0 ? KNOWN_FAULTY : KNOWN_OK;
}

const char *known_tail(const char *path, int depth)
{
    const char *p = path + strlen(path);

    for (; p > path; p--) {
        if (p[-1] == ':') break;
        if (p[-1] == '/' && !depth--) return p;
    }
    return depth > 0 ? NULL : p;
}

void known_escape(const char *name, char *out)
{
    for (; *name; name++) {
        /* a semicolon would end the field: any character instead */
        if (*name == ';') {
            *out++ = '?';
            continue;
        }
        if (strchr("#?()|~[]%*'", *name)) *out++ = '\'';
        *out++ = *name;
    }
    *out = 0;
}
