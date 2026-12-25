/**
 * @file calendar.c
 * @brief Calculations for the calendar sheet (portable).
 */
#include "calendar.h"

/**
 * @brief Test for a leap year.
 * @param year The year.
 * @return 1 for a leap year, else 0.
 */
static int leap(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int calendar_length(int year, int month)
{
    static const char length[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    return length[month - 1] + (month == 2 ? leap(year) : 0);
}

long calendar_days(int year, int month, int day)
{
    long days = day - 1;

    while (--month > 0) days += calendar_length(year, month);
    for (; year > 1978; year--) days += 365 + leap(year - 1);
    for (; year < 1978; year++) days -= 365 + leap(year);
    return days;
}

void calendar_date(long days, int *year, int *month, int *day)
{
    int y = 1978, m = 1;

    while (days < 0) days += 365 + leap(--y);
    while (days >= 365 + leap(y)) days -= 365 + leap(y++);
    while (days >= calendar_length(y, m)) days -= calendar_length(y, m++);
    *year = y;
    *month = m;
    *day = (int)days + 1;
}

int calendar_column(int year, int month, int first)
{
    int column = (int)((calendar_days(year, month, 1) - first) % 7);

    return column < 0 ? column + 7 : column;
}

void calendar_move(int *year, int *month, int step)
{
    int n = *year * 12 + *month - 1 + step;

    if (n < CALENDAR_MIN_YEAR * 12) n = CALENDAR_MIN_YEAR * 12;
    if (n > CALENDAR_MAX_YEAR * 12 + 11) n = CALENDAR_MAX_YEAR * 12 + 11;
    *year = n / 12;
    *month = n % 12 + 1;
}
