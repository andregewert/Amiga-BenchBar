/**
 * @file shots.c
 * @brief Names of the files and the chosen area (portable).
 */
#include <string.h>

#include "shots.h"

#define PREFIX     "Screenshot-"    /**< before the number */
#define SUFFIX     ".iff"           /**< after it */
#define DIGITS     3                /**< fewest digits */
#define NUMBER_MAX 99999999L        /**< larger ones are not from us */

/**
 * @brief Compare the beginning of a text without regard to case.
 * @param text The text.
 * @param start The beginning, letters of ASCII and other characters.
 * @return Non-zero if it is the same.
 */
static int begins(const char *text, const char *start)
{
    for (; *start; text++, start++) {
        int a = *text, b = *start;

        if (a >= 'A' && a <= 'Z') a += 'a' - 'A';
        if (b >= 'A' && b <= 'Z') b += 'a' - 'A';
        if (a != b) return 0;
    }
    return 1;
}

long shot_number(const char *name)
{
    long n = 0;

    if (!begins(name, PREFIX)) return 0;
    for (name += strlen(PREFIX); *name >= '0' && *name <= '9'; name++) {
        n = 10 * n + (*name - '0');
        if (n > NUMBER_MAX) return 0;
    }
    return begins(name, SUFFIX) && !name[strlen(SUFFIX)] ? n : 0;
}

void shot_name(long number, char *name)
{
    char digits[12];
    int n = 0;

    do digits[n++] = '0' + number % 10;
    while ((number /= 10) || n < DIGITS);
    strcpy(name, PREFIX);
    name += strlen(name);
    while (n) *name++ = digits[--n];
    strcpy(name, SUFFIX);
}

/**
 * @brief Put two edges in order and into the screen.
 * @param a One edge.
 * @param b The other one.
 * @param size Size of the screen.
 * @param[out] start The smaller one.
 * @param[out] length Their distance, with both.
 */
static void order(long a, long b, long size, long *start, long *length)
{
    long t;

    if (a > b) {
        t = a;
        a = b;
        b = t;
    }
    if (a < 0) a = 0;
    if (a >= size) a = size - 1;
    if (b < a) b = a;
    if (b >= size) b = size - 1;
    *start = a;
    *length = b - a + 1;
}

void shot_box(long x0, long y0, long x1, long y1, long width, long height, ShotBox *box)
{
    order(x0, x1, width, &box->left, &box->width);
    order(y0, y1, height, &box->top, &box->height);
}
