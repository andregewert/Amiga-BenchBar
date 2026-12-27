/**
 * @file known.h
 * @brief The list of known programs: its lines and the names in it (portable).
 *
 * A line is "file;category" or "file;category;displayed name". The first field
 * is an AmigaDOS pattern for the name of the program; with drawers before it
 * ("MUI/MUI") they have to fit, too. The category is one that
 * deskfile_find_category() knows, or "-" for programs that are never entered.
 * Lines that begin with ';' and blank lines are comments. The first line that
 * fits counts.
 */
#ifndef KNOWN_H
#define KNOWN_H

#define KNOWN_NAME   100    /**< longest displayed name, with NUL */
#define KNOWN_IGNORE (-1)   /**< category of programs that are never entered */

/** What a line is. */
enum KnownLine {
    KNOWN_OK,       /**< a program */
    KNOWN_BLANK,    /**< a comment */
    KNOWN_FAULTY    /**< not understood */
};

/** A line of the list. */
typedef struct Known {
    const char *pattern;    /**< pattern for the end of the path */
    const char *name;       /**< displayed name, "" for that of the file */
    int category;           /**< enum MainCategory or #KNOWN_IGNORE */
    int depth;              /**< number of drawers in the pattern */
} Known;

/**
 * @brief Read a line.
 * @param line The line without its end; it is modified, the result points into it.
 * @param[out] out The program, only for #KNOWN_OK.
 * @return An enum KnownLine.
 */
int known_parse(char *line, Known *out);

/**
 * @brief The end of a path that is compared with a pattern.
 * @param path The path.
 * @param depth Number of drawers in the pattern.
 * @return The name with that many drawers, NULL if the path has less.
 */
const char *known_tail(const char *path, int depth);

/**
 * @brief Make a pattern that fits only one name.
 * @param name The name of a file.
 * @param[out] out The pattern, at least twice as long as the name, and NUL.
 */
void known_escape(const char *name, char *out);

#endif
