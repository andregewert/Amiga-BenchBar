/**
 * @file calwin.c
 * @brief The window with the calendar sheet above the clock.
 */
#include <exec/types.h>
#include <dos/dos.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>

#include <proto/dos.h>
#include <proto/intuition.h>

#include <string.h>

#include "calendar.h"
#include "calwin.h"
#include "clock.h"
#include "popup.h"

static Canvas *canvas;          /**< pens and sizes */
static struct Window *win;      /**< the window or NULL */
static CalendarView view;       /**< what it shows */
static char title[48];          /**< name of the month and year */
static int year;                /**< the year shown */
static int month;               /**< the month shown, 1 to 12 */
static LONG today;              /**< day of the mark (struct DateStamp) */
static int ticks;               /**< calwin_tick() calls until the window became active */

/**
 * @brief The present day.
 * @return Its number, as in struct DateStamp.
 */
static LONG present_day(void)
{
    struct DateStamp now;

    DateStamp(&now);
    return now.ds_Days;
}

/** @brief Draw the month. */
static void show(void)
{
    int y, m, d, i, n;

    calendar_date(today, &y, &m, &d);
    view.today = y == year && m == month ? d : 0;
    view.first = calendar_column(year, month, clock_first_weekday());
    view.days = calendar_length(year, month);
    title[0] = 0;
    strncat(title, clock_month(month), sizeof title - 6);
    n = strlen(title);
    title[n++] = ' ';
    for (i = 3, y = year; i >= 0; i--, y /= 10) title[n + i] = '0' + y % 10;
    title[n + 4] = 0;
    draw_calendar(canvas, win, &view);
}

/**
 * @brief Go to another month.
 * @param step Number of months.
 */
static void move(int step)
{
    int y = year, m = month;

    calendar_move(&year, &month, step);
    if (y != year || m != month) show();
}

/** @brief Go to the present month. */
static void go_today(void)
{
    int day;

    today = present_day();
    calendar_date(today, &year, &month, &day);
    show();
}

BOOL calwin_open(Canvas *c, struct Window *bar)
{
    const char *months[12];
    int i, width, left;

    if (!clock_month(1)) return FALSE;
    canvas = c;
    view.title = title;
    view.hover = CAL_NONE;
    for (i = 0; i < 7; i++) view.weekday[i] = clock_weekday((clock_first_weekday() + i) % 7);
    for (i = 0; i < 12; i++) months[i] = clock_month(i + 1);
    width = draw_calendar_width(c, view.weekday, months);
    /* flush with the end of the bar, like the start menu at the other one */
    left = bar->LeftEdge + bar->Width - width;
    if (left + width > c->screen->Width) left = c->screen->Width - width;
    if (left < 0) left = 0;
    ticks = 0;
    win = popup_open(c, left, bar->TopEdge - CAL_ROWS * c->row_height - 2 * c->border, width,
                     CAL_ROWS * c->row_height, TRUE, EL_MENU, NULL);
    if (!win) return FALSE;
    go_today();
    return TRUE;
}

void calwin_close(void)
{
    popup_close(win);
    win = NULL;
}

BOOL calwin_is_open(void)
{
    return win != NULL;
}

BOOL calwin_owns(const void *id)
{
    return id && id == win;
}

ULONG calwin_signal(void)
{
    return win ? 1UL << win->UserPort->mp_SigBit : 0;
}

/**
 * @brief Highlight what is under the mouse.
 * @param part The part of the sheet.
 */
static void set_hover(CalendarPart part)
{
    if (part == view.hover) return;
    view.hover = part;
    draw_calendar_title(canvas, win, &view);
}

BOOL calwin_events(void)
{
    ULONG class;
    UWORD code;
    int x, y;

    while (popup_message(win, &class, &code, &x, &y)) {
        if (class == IDCMP_RAWKEY) {
            switch (code) {
            case KEY_ESC: return FALSE;
            case KEY_LEFT: case KEY_WHEEL_UP: move(-1); break;
            case KEY_RIGHT: case KEY_WHEEL_DOWN: move(1); break;
            case KEY_UP: move(-12); break;
            case KEY_DOWN: move(12); break;
            case KEY_RETURN: go_today(); break;
            }
            continue;
        }
        set_hover(draw_calendar_hit(canvas, win, x - win->LeftEdge, y - win->TopEdge));
        if (class != IDCMP_MOUSEBUTTONS || code != SELECTDOWN) continue;
        if (view.hover == CAL_PREVIOUS) move(-1);
        else if (view.hover == CAL_NEXT) move(1);
        else if (view.hover == CAL_TITLE) go_today();
    }
    return TRUE;
}

BOOL calwin_tick(const void *active)
{
    if (!win) return TRUE;
    if (active == win) ticks = POPUP_ACTIVATE_TICKS;
    else if (ticks >= POPUP_ACTIVATE_TICKS) return FALSE;
    else ticks++;
    if (present_day() != today) {
        today = present_day();
        show();
    }
    return TRUE;
}
