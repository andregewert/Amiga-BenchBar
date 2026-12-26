/**
 * @file applets.h
 * @brief The applets that the bar starts, and their order (portable).
 *
 * An applet is a program that shows a symbol beside the clock through
 * api/benchbar.h and is in one of the drawers #APPLETS_OWN and
 * #APPLETS_DRAWER. Its symbol has the name of its file.
 *
 * The setting is one text: the names in the order of the symbols, separated
 * by commas. A '-' before a name means that the bar does not start the applet;
 * the name still has its place, for an applet that is started otherwise. All
 * other symbols follow, sorted by their names.
 *
 * Switching an applet off removes its symbol as if the user had done so, which
 * ends the applet. The same happens to all of them when the bar ends.
 */
#ifndef APPLETS_H
#define APPLETS_H

#define APPLETS_OWN     "PROGDIR:Applets/"      /**< applets beside the program */
#define APPLETS_DRAWER  "SYS:Tools/Applets/"    /**< applets after the installation */

#define APPLET_MAX       16     /**< most applets */
#define APPLET_NAME_SIZE 32     /**< size of a name with NUL, see BAR_NAME_SIZE */
#define APPLETS_SIZE     (APPLET_MAX * (APPLET_NAME_SIZE + 1))  /**< size of the longest setting with NUL */

/** An applet. */
typedef struct Applet {
    char name[APPLET_NAME_SIZE];    /**< its name */
    int on;                         /**< whether the bar starts it */
} Applet;

/** The applets in their order. */
typedef struct AppletList {
    int count;                      /**< their number */
    Applet applet[APPLET_MAX];      /**< the applets */
} AppletList;

/**
 * @brief Read the setting.
 *
 * Empty and too long names, repeated ones and those for which there is no
 * room are left out.
 *
 * @param text The setting.
 * @param[out] l The applets.
 */
void applets_read(const char *text, AppletList *l);

/**
 * @brief Write the setting.
 * @param l The applets.
 * @param[out] text The setting, room for #APPLETS_SIZE characters.
 */
void applets_write(const AppletList *l, char *text);

/**
 * @brief Append an applet.
 * @param l The applets.
 * @param name Its name.
 * @param on Whether the bar starts it.
 * @return 0 if the list is full or has it already, or if the setting cannot
 *         hold the name.
 */
int applets_add(AppletList *l, const char *name, int on);

/**
 * @brief Find an applet.
 * @param l The applets.
 * @param name Its name.
 * @return Its place or -1.
 */
int applets_find(const AppletList *l, const char *name);

/**
 * @brief Exchange an applet with its neighbour.
 * @param l The applets.
 * @param i Its place.
 * @param step -1 for the one before it, 1 for the one after it.
 * @return Its new place, the old one if there is no such neighbour.
 */
int applets_move(AppletList *l, int i, int step);

/**
 * @brief Compare two names as the file systems do: without case.
 * @param a A name.
 * @param b Another one.
 * @return Non-zero if they are equal.
 */
int applets_same(const char *a, const char *b);

#endif
