/**
 * @file settings.h
 * @brief The user's settings and their text format (portable).
 *
 * The file has one "Key=Value" per line, in ISO-8859-1. Lines that are empty
 * or start with '#' or ';' are comments. Case does not matter. Unknown keys
 * and unusable values are ignored, so files of other versions can be read;
 * what is missing has its default value.
 *
 * Keys: AlwaysOnTop, Interval, ButtonContent (both, icons or text), MenuIcons, ButtonWidth,
 * Clock, ClockDate, MenuKey (a text, may be empty), Hints,
 * RecentApps, RecentCount, WindowKey (a text, may be empty),
 * QuickLaunch, AutoHide, Font (see settings_font()), Symbols, Attention,
 * Theme (a name or path, may be empty), BarWidth (percent), BarPosition (left, center or right). Switches are yes or no (also true/false, on/off, 1/0).
 * ButtonIcons of older files is read as ButtonContent: yes is both, no is text.
 */
#ifndef SETTINGS_H
#define SETTINGS_H

#define INTERVAL_MIN     50     /**< shortest interval (ms) */
#define INTERVAL_MAX     5000   /**< longest interval (ms) */
#define BUTTON_WIDTH_MIN 4      /**< narrowest window button (characters) */
#define BUTTON_WIDTH_MAX 80     /**< widest window button (characters) */

#define THEME_SIZE       128    /**< size of the name of the theme with NUL */

#define BAR_WIDTH_MIN    20     /**< narrowest bar (percent of the screen) */
#define BAR_WIDTH_MAX    100    /**< widest bar (percent of the screen) */

#define RECENT_COUNT_MIN 1      /**< fewest recent applications in the start menu */
#define RECENT_COUNT_MAX 10     /**< most recent applications in the start menu */

#define HOTKEY_SIZE    64     /**< room for the description of a key with NUL */

#define FONT_SIZE        64     /**< room for the font with NUL */
#define FONT_MIN         6      /**< smallest height of a font */
#define FONT_MAX         40     /**< largest height of a font */

/** What the start button and the window buttons show, in the order of the words in settings.c. */
enum ButtonContent {
    CONTENT_BOTH,       /**< icon and text */
    CONTENT_ICONS,      /**< only the icon */
    CONTENT_TEXT,       /**< only the text */
    CONTENT_COUNT       /**< their number */
};

/** Where a bar is that is narrower than the screen, in the order of the words in settings.c. */
enum BarPosition {
    POSITION_LEFT,      /**< at the left edge */
    POSITION_CENTER,    /**< in the middle */
    POSITION_RIGHT,     /**< at the right edge */
    POSITION_COUNT      /**< their number */
};

/** The user's settings. */
typedef struct Settings {
    int on_top;         /**< whether the bar stays in front of all windows */
    int auto_hide;      /**< whether the bar disappears while it is not used */
    int interval;       /**< time between two looks at the windows (ms) */
    int button_content; /**< what the buttons show, enum ButtonContent */
    int bar_width;      /**< width of the bar (percent of the screen) */
    int bar_position;   /**< where a narrower bar is, enum BarPosition */
    int menu_icons;     /**< whether the start menu has icons */
    int button_width;   /**< largest width of a window button (characters) */
    int clock;          /**< whether the bar has a clock */
    int clock_date;     /**< whether the clock shows the date, too */
    int hints;          /**< whether resting the mouse shows hints */
    int quick;          /**< whether the bar has quick launch buttons */
    int symbols;        /**< whether symbols of other programs are shown */
    int attention;      /**< whether windows that need attention are highlighted */
    int recent;         /**< whether the start menu has the applications started last */
    int recent_count;   /**< how many of them */
    char menu_key[HOTKEY_SIZE];   /**< key for the start menu, description for
                                         commodities.library, "" for none */
    char window_key[HOTKEY_SIZE];   /**< key for the next window, the same way */
    char theme[THEME_SIZE]; /**< name or path of the theme, "" for none, see themefile_read() */
    char font[FONT_SIZE];           /**< font, "" for that of the screen; see settings_font() */
} Settings;

/**
 * @brief Set the default values.
 * @param[out] s The settings.
 */
void settings_defaults(Settings *s);

/**
 * @brief Read the text of a settings file.
 *
 * Numbers out of range become the nearest valid one, texts that are too long
 * are ignored.
 *
 * @param text The text, terminated with NUL.
 * @param[in,out] s The settings; what is not in the text stays.
 */
void settings_parse(const char *text, Settings *s);

/**
 * @brief Write settings into the text of a settings file.
 *
 * Lines with known keys get the new values, all others (comments, unknown
 * keys) stay as they are. Missing keys are appended.
 *
 * @param old The present text, "" for a new file.
 * @param s The settings.
 * @param[out] out The new text.
 * @param size Size of this buffer.
 * @return 0 if the buffer is too small.
 */
int settings_write(const char *old, const Settings *s, char *out, int size);

/**
 * @brief Take the setting for the font apart.
 * @param font The setting: name and height, e.g. "helvetica.font/13".
 * @param[out] name The name with ".font".
 * @param size Size of the buffer; #FONT_SIZE + 8 is always enough.
 * @return The height, limited to #FONT_MIN and #FONT_MAX, 0 if there is no
 *         usable font.
 */
int settings_font(const char *font, char *name, int size);

/**
 * @brief Limit an interval to the valid range.
 * @param ms The interval.
 * @return The limited interval.
 */
int settings_interval(long ms);

#endif
