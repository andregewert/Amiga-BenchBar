/**
 * @file draw.h
 * @brief Drawing the bar.
 *
 * Everything is drawn into an off-screen bitmap and copied to the window in
 * one go, so nothing flickers. The look is only defined in draw.c: other
 * styles (patterns, round corners) replace the functions there. The bitmap
 * has no layer, so nothing is clipped: drawing must stay inside the bar.
 */
#ifndef DRAW_H
#define DRAW_H

#include <intuition/intuition.h>
#include <intuition/screens.h>

#include "groups.h"
#include "icons.h"
#include "layout.h"
#include "pattern.h"
#include "theme.h"
#include "tray.h"
#include "winlist.h"

/** @name Pens of an element that follow those of enum ThemeColor */
/** @{ */
#define PEN_LIGHT2 COL_COUNT        /**< inner light line of a double frame, -1: none */
#define PEN_DARK2  (COL_COUNT + 1)  /**< inner dark line of a double frame, -1: none */
#define PEN_FAINT  (COL_COUNT + 2)  /**< text that cannot be chosen, on a pattern, -1: none */
#define PEN_COUNT  (COL_COUNT + 3)  /**< number of pens of an element */
/** @} */

/** What is needed for drawing. */
typedef struct Canvas {
    struct Screen *screen;      /**< the screen of the bar */
    struct DrawInfo *dri;       /**< its pens and font */
    struct TextFont *font;      /**< the font in use */
    BOOL own_font;              /**< whether that was opened by us */
    int ink_top;                /**< empty lines of the font above the capitals */
    int ink_height;             /**< height of the capitals */
    Theme theme;                /**< the look */
    LONG pen[EL_COUNT][PEN_COUNT];      /**< the pens of the elements */
    Pattern bar_pattern;        /**< picture of the bar */
    Pattern menu_pattern;       /**< picture of start menu and calendar */
    Pattern search_pattern;     /**< picture of the text field of the search */
    Pattern tint[EL_COUNT];     /**< these patterns with the translucent colour of an element over them */
    BOOL mixing;                /**< whether pictures can be mixed on the screen, see tint_possible() */
    const Pattern *ground;      /**< area of the menu window being drawn, or NULL */
    LONG held[EL_COUNT * (PEN_COUNT + 1) + 3];    /**< pens to be released */
    int held_count;             /**< their number */
    BOOL dither;                /**< whether the active button has a pattern, for want of a colour */
    struct BitMap *bitmap;      /**< the off-screen bitmap */
    struct RastPort rp;         /**< draws into the bitmap */
    struct BitMap *pressed;     /**< the buttons of draw_targets() pressed, at the same place, or NULL */
    int pressed_width;          /**< width of that bitmap */
    int pressed_count;          /**< number of buttons in it, -1: to be drawn again */
    Box pressed_box[QUICK_MAX]; /**< where they are */
    int width;                  /**< width of the bar; at first that of the screen, the caller may reduce it */
    int height;                 /**< height of the bar, from the font */
    int button_height;          /**< height of the buttons */
    int row_height;             /**< height of a menu row without icon */
    int icon_row_height;        /**< height of a row in a menu with icons */
    int border;                 /**< space between the edge of a menu and its rows */
    int arrow;                  /**< half the height of an arrow */
} Canvas;

/** What the bar shows. */
typedef struct BarState {
    WinList windows;            /**< the windows */
    Groups groups;              /**< which of them share a button; as many buttons as in the layout, or more */
    const char *label[BUTTONS_MAX]; /**< text of each button */
    BOOL programs;              /**< whether icons of program files (#ICON_PROGRAM) are shown */
    const void *current;        /**< the window shown as active, or NULL */
    BOOL merged;                /**< whether applications for quick launch are among the buttons
                                     (#QUICK_MERGED); then those with windows are marked */
    int pressed;                /**< button held down (see layout_hit()) */
    BOOL flash;                 /**< whether WinEntry.urgent is visible at the moment */
    BOOL menu;                  /**< whether the start menu is open */
    int content;                /**< what window buttons and start button show, enum ButtonContent */
    int quick_count;            /**< number of applications for quick launch */
    short quick[QUICK_MAX];     /**< these applications, places in the list */
    const Tray *tray;           /**< symbols of other programs, as many as in the layout */
    const char *clock;          /**< text of the clock; unused if the layout has none */
} BarState;

/**
 * @brief Prepare drawing on a screen and compute the sizes.
 * @param[out] c The canvas; draw_exit() must be called even after a failure.
 * @param screen The screen; it must stay open until draw_exit().
 * @param font The font, see settings_font(); "" for that of the screen, which
 *             is also used if the font cannot be opened.
 * @param theme The look, is copied.
 * @return TRUE on success.
 */
BOOL draw_init(Canvas *c, struct Screen *screen, const char *font, const Theme *theme);

/**
 * @brief Free what draw_init() allocated.
 * @param c The canvas.
 */
void draw_exit(Canvas *c);

/**
 * @brief Width of the start button.
 * @param c The canvas.
 * @param content What it shows, enum ButtonContent.
 * @return The width.
 */
int draw_start_width(Canvas *c, int content);

/**
 * @brief Wanted width of a window button.
 * @param c The canvas.
 * @param chars Room for the title in characters, not used without titles.
 * @param content What it shows, enum ButtonContent.
 * @return The width.
 */
int draw_button_width(const Canvas *c, int chars, int content);

/**
 * @brief Width of the clock.
 *
 * All digits count as the widest one, so the width does not change with
 * every minute in a proportional font.
 *
 * @param c The canvas.
 * @param text Its text.
 * @return The width.
 */
int draw_clock_width(Canvas *c, const char *text);

/**
 * @brief Draw the whole bar.
 * @param c The canvas.
 * @param win The window of the bar.
 * @param l The geometry.
 * @param s What to show.
 */
void draw_bar(Canvas *c, struct Window *win, const Layout *l, const BarState *s);

/**
 * @brief Find the buttons of applications, on which files can be dropped.
 * @param l The geometry.
 * @param s What the bar shows.
 * @param[out] count Their number, up to #QUICK_MAX.
 * @return The buttons: those for quick launch, or the first window buttons.
 */
const Box *draw_targets(const Layout *l, const BarState *s, int *count);

/**
 * @brief Prepare the picture of all buttons of draw_targets() being pressed.
 *
 * It is shown while something is dragged over a button, when nothing but copying
 * is possible. Quick launch buttons are only drawn if they have changed since the last call; the caller sets
 * Canvas.pressed_count to -1 if the applications or their icons have changed.
 *
 * @param c The canvas; its field pressed may become another bitmap.
 * @param l The geometry.
 * @param s What the bar shows.
 */
void draw_pressed(Canvas *c, const Layout *l, const BarState *s);

#define POPUP_BORDER 2  /**< room for the frame of a menu, see Canvas.border */

#define NO_ICON (-1)    /**< draw_popup_row(): row without icon */

/** @name Flags of a menu row */
/** @{ */
#define ROW_ACTIVE   1  /**< under the mouse */
#define ROW_SUBMENU  2  /**< arrow to the right */
#define ROW_UP       4  /**< arrow for scrolling up, no label */
#define ROW_DOWN     8  /**< arrow for scrolling down, no label */
#define ROW_DISABLED 16 /**< cannot be chosen */
#define ROW_SEPARATOR 32 /**< line at the upper edge */
#define ROW_PLAIN    128 /**< in a context menu */
#define ROW_ICONS    256 /**< in a menu with icons, Canvas.icon_row_height high */
#define ROW_WINDOW   512 /**< a window, with a mark for its state; the others are such states */
#define ROW_HIDDEN   1024 /**< it is hidden */
#define ROW_CURRENT  2048 /**< it is the active one */
#define ROW_ALERT    4096 /**< it needs attention */
/* 64 is ROW_LEFT in draw.c */
/** @} */

/**
 * @brief Width a menu needs for a row.
 * @param c The canvas.
 * @param text Its label.
 * @param element #EL_MENU or #EL_CONTEXT.
 * @param icon Whether it has an icon.
 * @return The width with all spaces, the arrow and the frame.
 */
int draw_popup_width(Canvas *c, const char *text, int element, BOOL icon);

/**
 * @brief Additional width of rows with #ROW_WINDOW.
 * @param c The canvas.
 * @return The width of the mark with the space beside it.
 */
int draw_mark_width(const Canvas *c);

/**
 * @brief Width of a hint, which has one row without icon and arrow.
 * @param c The canvas.
 * @param text Its text.
 * @return The width with the frame.
 */
int draw_tip_width(Canvas *c, const char *text);

/**
 * @brief Draw the text of a hint into a window with a plain frame.
 * @param c The canvas.
 * @param win The window.
 * @param text The text.
 */
void draw_tip(Canvas *c, struct Window *win, const char *text);

/**
 * @brief Fill the area of a menu window as if nothing was visible through it.
 *
 * The functions that draw in a menu window take its area from the UserData of
 * the window, a Pattern or NULL, see backdrop.h.
 *
 * @param c The canvas.
 * @param rp Where to draw.
 * @param width Width of the window.
 * @param height Its height.
 * @param element What the window is, see draw_popup_frame().
 */
void draw_popup_ground(Canvas *c, struct RastPort *rp, int width, int height, int element);

/**
 * @brief Draw the frame of a menu. Has to be the first drawing in the window.
 * @param c The canvas.
 * @param win The window of the menu.
 * @param element #EL_MENU, #EL_CONTEXT, #EL_SWITCHER or #EL_HINT.
 */
void draw_popup_frame(Canvas *c, struct Window *win, int element);

/**
 * @brief Draw a row of a menu.
 * @param c The canvas.
 * @param win The window of the menu.
 * @param row Number of the row.
 * @param text The label.
 * @param app Application whose icon is shown or #ICON_MOTIF, see icons_draw(),
 *            or #NO_ICON.
 * @param flags ROW_...
 */
void draw_popup_row(Canvas *c, struct Window *win, int row, const char *text, int app,
                    int flags);

#define SWITCH_ICON ICON_MAX    /**< width and height of the icons in the window switcher */

/**
 * @brief The icon of a window.
 * @param s What the bar shows.
 * @param entry The window.
 * @return Its application, #ICON_PROGRAM or #ICON_MOTIF, see icons_draw().
 */
int draw_window_icon(const BarState *s, const WinEntry *entry);

/**
 * @brief Width of a title in the window switcher.
 * @param c The canvas.
 * @param text The title.
 * @return The width with the mark for the state, without the frame of the window.
 */
int draw_switch_width(Canvas *c, const char *text);

/**
 * @brief Draw the icon of a window in the window switcher.
 * @param c The canvas.
 * @param win The switcher.
 * @param place Where the icon is, relative to the area inside the frame.
 * @param icon See draw_window_icon().
 * @param flags #ROW_ACTIVE if it is chosen, #ROW_HIDDEN, #ROW_ALERT.
 */
void draw_switch_icon(Canvas *c, struct Window *win, const Box *place, int icon, int flags);

/**
 * @brief Draw the title of the chosen window in the window switcher.
 * @param c The canvas.
 * @param win The switcher.
 * @param place Where the title is, relative to the area inside the frame.
 * @param text The title.
 * @param flags #ROW_HIDDEN, #ROW_CURRENT.
 */
void draw_switch_title(Canvas *c, struct Window *win, const Box *place, const char *text, int flags);

#define FIELD_MAX 63    /**< longest text of draw_search_field() */

/**
 * @brief Draw the text field of the search in the first row of a menu.
 *
 * If the text is too long, the part with the cursor is visible.
 *
 * @param c The canvas.
 * @param win The window of the menu; around the field its area is not drawn.
 * @param text The text, at most #FIELD_MAX characters.
 * @param cursor The character the cursor stands before.
 * @param height Height of the row.
 */
void draw_search_field(Canvas *c, struct Window *win, const char *text, int cursor,
                       int height);

#define CAL_ROWS 8      /**< rows of the calendar: title, weekdays, six weeks */

/** Parts of the calendar that can be clicked. */
typedef enum CalendarPart {
    CAL_NONE,           /**< nothing */
    CAL_PREVIOUS,       /**< the arrow to the previous month */
    CAL_NEXT,           /**< the arrow to the next month */
    CAL_TITLE           /**< name of the month */
} CalendarPart;

/** What the calendar shows. */
typedef struct CalendarView {
    const char *title;          /**< name of the month and year */
    const char *weekday[7];     /**< short names of the weekdays, in the order of the columns */
    int first;                  /**< column of the first day, 0 to 6 */
    int days;                   /**< number of days */
    int today;                  /**< the day to be marked, 0: none */
    CalendarPart hover;         /**< the part under the mouse */
} CalendarView;

/**
 * @brief Width of the calendar, the same for all months.
 * @param c The canvas.
 * @param weekdays Short names of the 7 weekdays.
 * @param months Names of the 12 months.
 * @return The width with the frame.
 */
int draw_calendar_width(Canvas *c, const char *const *weekdays, const char *const *months);

/**
 * @brief Draw the first row of the calendar: arrows and name of the month.
 * @param c The canvas.
 * @param win The window of the calendar.
 * @param v What to show.
 */
void draw_calendar_title(Canvas *c, struct Window *win, const CalendarView *v);

/**
 * @brief Draw the whole calendar.
 * @param c The canvas.
 * @param win The window of the calendar.
 * @param v What to show.
 */
void draw_calendar(Canvas *c, struct Window *win, const CalendarView *v);

/**
 * @brief Find the part of the calendar at a position.
 * @param c The canvas.
 * @param win The window of the calendar.
 * @param x Horizontal position in the window.
 * @param y Vertical position in the window.
 * @return The part.
 */
CalendarPart draw_calendar_hit(const Canvas *c, const struct Window *win, int x, int y);

#endif
