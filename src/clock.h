/**
 * @file clock.h
 * @brief Text of the clock and names for the calendar, from the user's locale.
 */
#ifndef CLOCK_H
#define CLOCK_H

#include <exec/types.h>

/** @brief Read the user's formats. To be called after locale_open(). */
void clock_open(void);

/** @brief Free the formats. To be called before locale_close(). */
void clock_close(void);

/**
 * @brief Look at the time.
 * @param date Whether the text has the date, too.
 * @return TRUE if the text has changed.
 */
BOOL clock_update(BOOL date);

/**
 * @brief The text of the last clock_update().
 * @return The time, with the date before it if wanted.
 */
const char *clock_text(void);

/**
 * @brief The present date in the long format of the locale.
 * @return The date, valid until the next call; "" without locale.library.
 */
const char *clock_long_date(void);

/**
 * @brief Name of a month.
 * @param month The month, 1 to 12.
 * @return The name, valid until clock_close(); NULL without locale.library.
 */
const char *clock_month(int month);

/**
 * @brief Short name of a weekday.
 * @param day The day, 0 is Sunday.
 * @return The name, valid until clock_close(); NULL without locale.library.
 */
const char *clock_weekday(int day);

/**
 * @brief The day a week starts with.
 * @return The day, 0 is Sunday.
 */
int clock_first_weekday(void);

#endif
