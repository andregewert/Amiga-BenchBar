/**
 * @file progscan.h
 * @brief Searches drawers for known programs that can get an entry.
 *
 * Used by AppScan and AppDbEditor. It only reports what it finds, the caller
 * writes the entries (deskprog_write()).
 *
 * The known programs come from two lists (known.h): KnownPrograms.user of the
 * user and KnownPrograms, which comes along. Each is looked for in the drawer of
 * the program first, then in S:. The user's lines come first, so they win.
 *
 * The drawers are read level by level. So the program itself comes before copies
 * of it in drawers further down, and only the first one with a certain displayed
 * name counts. A program needs an icon of its own: the drawers are only searched
 * for .info files, and only the files that belong to them are opened.
 *
 * One call of progscan_step() reads one drawer, so that a window can handle its
 * events in between. Ctrl-C ends a step early; the signal stays set.
 *
 * Order: progscan_new(), the lists, progscan_entries(), then progscan_add() and
 * progscan_step() as often as needed, progscan_free().
 */
#ifndef PROGSCAN_H
#define PROGSCAN_H

#include <exec/types.h>

/** What a file is. */
enum ProgscanResult {
    PROGSCAN_KNOWN,     /**< a known program without entry */
    PROGSCAN_PRESENT,   /**< a known program that has an entry */
    PROGSCAN_COPY,      /**< the name was found before or has an entry */
    PROGSCAN_UNKNOWN    /**< an unknown program without entry */
};

/** What progscan_step() did. */
enum ProgscanStep {
    PROGSCAN_END,       /**< nothing, there are no more drawers */
    PROGSCAN_READ,      /**< a drawer was read */
    PROGSCAN_SKIPPED,   /**< a drawer could not be read completely */
    PROGSCAN_FAILED     /**< no memory, or the caller wants to stop */
};

/**
 * @brief Gets the programs that are found.
 * @param result An enum ProgscanResult.
 * @param path The complete path, only valid during the call.
 * @param name The displayed name, only valid during the call.
 * @param category An enum MainCategory.
 * @param data The caller's data.
 * @return FALSE to stop.
 */
typedef BOOL (*ProgscanUse)(int result, const char *path, const char *name, int category, void *data);

/**
 * @brief Gets the faulty lines of the lists, which are left out.
 * @param file Path of the list.
 * @param line Number of the line.
 * @param data The caller's data.
 */
typedef void (*ProgscanFaulty)(const char *file, LONG line, void *data);

/** A search. */
typedef struct ProgScan ProgScan;

/**
 * @brief Begin a search.
 * @param unknown TRUE to look for unknown programs instead of the known ones;
 *                each name is reported once.
 * @param use Gets the programs.
 * @param faulty Gets the faulty lines, may be NULL.
 * @param data Passed on to both.
 * @return The search or NULL if there is no memory.
 */
ProgScan *progscan_new(BOOL unknown, ProgscanUse use, ProgscanFaulty faulty, void *data);

/**
 * @brief End a search.
 * @param s The search or NULL.
 */
void progscan_free(ProgScan *s);

/**
 * @brief Read a list of known programs. The lines of earlier ones win.
 * @param s The search.
 * @param file Its path.
 * @return 0 or the DOS error code.
 */
LONG progscan_list(ProgScan *s, const char *file);

/**
 * @brief Read the usual lists of known programs.
 * @param s The search.
 * @param[out] file The list that made the error.
 * @return 0 or the DOS error code; ERROR_OBJECT_NOT_FOUND if there is none at all.
 */
LONG progscan_lists(ProgScan *s, const char **file);

/**
 * @brief Note the programs that have an entry in the current directory.
 * @param s The search.
 * @param text Buffer for DESKIO_MAX characters and NUL.
 * @return 0 or the DOS error code.
 */
LONG progscan_entries(ProgScan *s, char *text);

/**
 * @brief Add a drawer to those that are still to be searched.
 * @param s The search.
 * @param path Its path.
 * @return 0 or the DOS error code.
 */
LONG progscan_add(ProgScan *s, const char *path);

/**
 * @brief The drawer that is searched next, or was the reason of an error.
 * @param s The search.
 * @return Its path; after #PROGSCAN_READ that of the drawer that was read.
 */
const char *progscan_path(const ProgScan *s);

/**
 * @brief Search the next drawer. Those in it are added to the end.
 * @param s The search.
 * @param[out] error The DOS error code for #PROGSCAN_SKIPPED and #PROGSCAN_FAILED; 0 if
 *             the caller has stopped it.
 * @return An enum ProgscanStep.
 */
int progscan_step(ProgScan *s, LONG *error);

#endif
