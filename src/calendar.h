/**
 * @file calendar.h
 * @brief Calculations for the calendar sheet (portable).
 *
 * Days are counted like in struct DateStamp: day 0 is 1 January 1978, a
 * Sunday. Days before that are negative.
 */
#ifndef CALENDAR_H
#define CALENDAR_H

#define CALENDAR_MIN_YEAR 1900  /**< first year that can be shown */
#define CALENDAR_MAX_YEAR 2199  /**< last year that can be shown */

/**
 * @brief Number of days of a month.
 * @param year The year.
 * @param month The month, 1 to 12.
 * @return 28 to 31.
 */
int calendar_length(int year, int month);

/**
 * @brief Number of a date.
 * @param year The year, from #CALENDAR_MIN_YEAR on.
 * @param month The month, 1 to 12.
 * @param day The day, 1 to 31.
 * @return Days since 1 January 1978.
 */
long calendar_days(int year, int month, int day);

/**
 * @brief Date of a day.
 * @param days Days since 1 January 1978.
 * @param[out] year The year.
 * @param[out] month The month, 1 to 12.
 * @param[out] day The day, 1 to 31.
 */
void calendar_date(long days, int *year, int *month, int *day);

/**
 * @brief Column of the first day of a month in the sheet.
 * @param year The year.
 * @param month The month, 1 to 12.
 * @param first The weekday of the first column, 0 is Sunday.
 * @return The column, 0 to 6.
 */
int calendar_column(int year, int month, int first);

/**
 * @brief Go to another month, not beyond the years that can be shown.
 * @param[in,out] year The year.
 * @param[in,out] month The month, 1 to 12.
 * @param step Number of months, may be negative.
 */
void calendar_move(int *year, int *month, int step);

#endif
