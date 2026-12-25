/**
 * @file settings.h
 * @brief The user's settings and their text format (portable).
 *
 * The file has one "Key=Value" per line, in ISO-8859-1. Lines that are empty
 * or start with '#' or ';' are comments. Case does not matter. Unknown keys
 * and unusable values are ignored, so files of other versions can be read;
 * what is missing has its default value.
 *
 * Keys: AlwaysOnTop, Interval, ButtonIcons, MenuIcons, ButtonWidth. Switches
 * are yes or no (also true/false, on/off, 1/0).
 */
#ifndef SETTINGS_H
#define SETTINGS_H

#define INTERVAL_MIN     50     /**< shortest interval (ms) */
#define INTERVAL_MAX     5000   /**< longest interval (ms) */
#define BUTTON_WIDTH_MIN 4      /**< narrowest window button (characters) */
#define BUTTON_WIDTH_MAX 80     /**< widest window button (characters) */

/** The user's settings. */
typedef struct Settings {
    int on_top;         /**< whether the bar stays in front of all windows */
    int interval;       /**< time between two looks at the windows (ms) */
    int button_icons;   /**< whether window buttons have icons */
    int menu_icons;     /**< whether the start menu has icons */
    int button_width;   /**< largest width of a window button (characters) */
} Settings;

/**
 * @brief Set the default values.
 * @param[out] s The settings.
 */
void settings_defaults(Settings *s);

/**
 * @brief Read the text of a settings file.
 *
 * Numbers out of range become the nearest valid one.
 *
 * @param text The text, terminated with NUL.
 * @param[in,out] s The settings; what is not in the text stays.
 */
void settings_parse(const char *text, Settings *s);

/**
 * @brief Limit an interval to the valid range.
 * @param ms The interval.
 * @return The limited interval.
 */
int settings_interval(long ms);

#endif
