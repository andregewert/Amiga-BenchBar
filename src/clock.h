/**
 * @file clock.h
 * @brief Text of the clock, in the format of the user's locale.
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

#endif
