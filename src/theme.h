/**
 * @file theme.h
 * @brief A theme: colours, frames, text styles and spaces (portable).
 *
 * The file has sections with one "Key=Value" per line, in ISO-8859-1. Lines
 * that are empty or start with '#' or ';' are comments. Case does not matter.
 * Unknown sections and keys and unusable values are ignored. The file
 * themes/Example.theme describes all keys for the user.
 *
 * What a theme leaves out comes from another element (see theme_parse()) or
 * stays as it is without a theme. The colours for that depend on the screen,
 * so they are not in here: they are #THEME_SCREEN.
 */
#ifndef THEME_H
#define THEME_H

#include "settings.h"

#define THEME_SCREEN (-1L)  /**< a colour: that of the screen for this purpose */
#define THEME_NONE   (-2L)  /**< #COL_BACK: the bar or the menu is visible instead */
#define THEME_PATH   256    /**< size of the path of a picture with NUL */
#define THEME_SPACE_MAX 24  /**< largest space */

/** What can have its own look. An element comes after the one it takes its values from. */
enum ThemeElement {
    EL_BAR,             /**< the bar */
    EL_START,           /**< the start button */
    EL_BUTTON,          /**< the button of a window */
    EL_ACTIVE,          /**< the button of the active window */
    EL_HIDDEN,          /**< the button of a hidden window */
    EL_ALERT,           /**< the button of a window that needs attention */
    EL_CLOCK,           /**< clock and symbols */
    EL_MENU,            /**< start menu and calendar */
    EL_SELECTED,        /**< the row under the mouse, the present day */
    EL_SEARCH,          /**< the text field of the search in the start menu */
    EL_CONTEXT,         /**< context menus */
    EL_HINT,            /**< hints */
    EL_BADGE,           /**< the number of windows on a button, see badge.h */
    EL_QUICK,           /**< a quick launch button, the application has no window */
    EL_MARKER,          /**< the mark of applications with windows, only its area has a colour */
    EL_SWITCHER,        /**< the window switcher */
    EL_SECTIONS,        /**< number of elements with a section in the file */
    EL_CONTEXT_SELECTED = EL_SECTIONS,  /**< the row under the mouse in a context menu */
    EL_SWITCHER_SELECTED,   /**< the chosen window in the window switcher */
    EL_COUNT            /**< number of all elements */
};

/** The colours of an element. */
enum ThemeColor {
    COL_BACK,           /**< the area */
    COL_LIGHT,          /**< the light edge */
    COL_DARK,           /**< the dark edge */
    COL_TEXT,           /**< the text */
    COL_EFFECT,         /**< shadow or outline of the text */
    COL_CURSOR,         /**< the cursor, only in #EL_SEARCH; #THEME_SCREEN: that of the text */
    COL_COUNT           /**< their number */
};

/** The frames, in the order of the words in theme.c. */
enum ThemeFrame {
    FRAME_NONE,         /**< none */
    FRAME_FLAT,         /**< one line in the dark colour */
    FRAME_RAISED,       /**< a light and a dark line */
    FRAME_DOUBLE,       /**< the same with a second line inside */
    FRAME_COUNT         /**< their number */
};

/** What marks the buttons of applications that have windows, in the order of the words in theme.c. */
enum ThemeMarker {
    MARKER_NONE,        /**< nothing */
    MARKER_DOT,         /**< a dot */
    MARKER_LINE,        /**< a line */
    MARKER_COUNT        /**< their number */
};

/** @name Styles of a text */
/** @{ */
#define STYLE_BOLD    1 /**< bold */
#define STYLE_ITALIC  2 /**< italic */
#define STYLE_SHADOW  4 /**< with a shadow to the lower right */
#define STYLE_OUTLINE 8 /**< with an outline */
/** @} */

/** The look of an element. */
typedef struct ThemeLook {
    long color[COL_COUNT];  /**< the colours (0xRRGGBB), #THEME_SCREEN or #THEME_NONE */
    int frame;              /**< enum ThemeFrame */
    int style;              /**< STYLE_... */
    int pad_x;              /**< space beside the text */
    int opacity;            /**< how opaque the area is, 0 to 100 percent; always 100 for bar and hints */
} ThemeLook;

/** A theme. */
typedef struct Theme {
    ThemeLook look[EL_COUNT];   /**< the elements */
    char bar_pattern[THEME_PATH];   /**< picture for the bar as in the file, "": none */
    char menu_pattern[THEME_PATH];  /**< picture for start menu and calendar */
    char search_pattern[THEME_PATH];    /**< picture for the text field of the search */
    int bar_margin;             /**< space around the buttons */
    int bar_spacing;            /**< space between two window buttons */
    int bar_pad_y;              /**< space above and below the text of a button */
    int bar_icon;               /**< width and height of the icons in the bar: 16, 24 or 32 */
    int menu_icon;              /**< the same in the start menu */
    int symbol_size;            /**< the same for the symbols beside the clock */
    int badge_visible;          /**< whether #EL_BADGE is shown at all */
    int badge_round;            /**< whether the area of #EL_BADGE is round */
    int marker;                 /**< enum ThemeMarker */
    int marker_size;            /**< size of the dot or the line in pixels, at least 1 */
    int menu_margin;            /**< space between frame and rows of a menu */
    int menu_pad_y;             /**< space above and below the text of a row */
    Settings suggested;         /**< settings from the section Settings, see settings_merge() */
} Theme;

/**
 * @brief Read a theme.
 *
 * Start button, window buttons, clock and menu take what they lack from the
 * bar, the other buttons from the window button, context menus and hints
 * their space from the menu. Exceptions: selected rows and buttons that need
 * attention keep the colours of the screen, else they could not be told from
 * the others. Edges and effects that are missing are made from the area, if
 * the section has a colour for that.
 *
 * The text field of the search is brighter than the menu if the text is dark,
 * else darker, so that it can be told from the menu. If the menu has the colours
 * of the screen, it does as well.
 *
 * How opaque an area is belongs to its colour: who takes the colour from
 * another section also takes that. Buttons and selected rows that are not
 * visible at all have the colour #THEME_NONE.
 *
 * Context menus show the selected row like the start menu if the theme has
 * colours for both, else inverted.
 *
 * The window switcher looks like the menu, also with its picture, and the chosen
 * window like the row under the mouse.
 *
 * The number of windows has the colours of its button the other way round. That
 * is known only when it is drawn, so colours that the theme does not give stay
 * #THEME_SCREEN. If there is only one for area or text, the other one is black
 * or white.
 *
 * Quick launch buttons have no area and no frame unless the theme gives them. The
 * mark has the colour of the text of its button (#THEME_SCREEN) if the theme gives
 * none.
 *
 * @param text The text of the file; "" gives the look without a theme.
 * @param[out] t The theme. All its bytes are set, so themes can be compared
 *               with memcmp().
 */
void theme_parse(const char *text, Theme *t);

#endif
