/**
 * @file notes.c
 * @brief What Notes calculates: end of the text, place of its window (portable).
 */
#include <string.h>

#include "notes.h"

#define MIN_WIDTH  80       /**< smallest width */
#define MIN_HEIGHT 50       /**< smallest height */
#define NUMBER_MAX 99999L   /**< largest number in the text of a place */

long notes_length(const char *text)
{
    long n = strlen(text);

    while (n > 0 && (text[n - 1] == '\n' || text[n - 1] == '\r')) n--;
    return n;
}

/**
 * @brief Limit a number.
 * @param n The number.
 * @param min The smallest value; more important than the largest one.
 * @param max The largest value.
 * @return The limited number.
 */
static long limit(long n, long min, long max)
{
    if (n > max) n = max;
    return n < min ? min : n;
}

void notes_area(const NotesBox *symbol, long screen_width, long screen_height, NotesBox *area)
{
    long bottom = symbol->top + symbol->height;

    area->left = 0;
    area->width = screen_width;
    if (symbol->top >= screen_height - bottom) {
        area->top = 0;
        area->height = symbol->top;
    } else {
        area->top = bottom;
        area->height = screen_height - bottom;
    }
}

void notes_fit(NotesBox *box, const NotesBox *area)
{
    box->width = limit(box->width, MIN_WIDTH, area->width);
    box->height = limit(box->height, MIN_HEIGHT, area->height);
    box->left = limit(box->left, area->left, area->left + area->width - box->width);
    box->top = limit(box->top, area->top, area->top + area->height - box->height);
}

void notes_attach(NotesBox *box, const NotesBox *symbol, const NotesBox *area)
{
    if (box->height > area->height) box->height = area->height;
    box->left = symbol->left + symbol->width - box->width;
    box->top = area->top < symbol->top ? symbol->top - box->height : area->top;
    notes_fit(box, area);
}

void notes_size(NotesBox *box, const NotesBox *area, long x, long y)
{
    long right = box->left + box->width, bottom = box->top + box->height;

    if (x >= 0) {
        box->left = limit(x, area->left, right - MIN_WIDTH);
        box->width = right - box->left;
    }
    if (y >= 0 && area->top == 0) {
        box->top = limit(y, 0, bottom - MIN_HEIGHT);
        box->height = bottom - box->top;
    } else if (y >= 0) {
        box->height = limit(y + 1, box->top + MIN_HEIGHT, area->top + area->height) - box->top;
    }
}

long notes_line_ends(const char *text)
{
    long n = 0;

    for (; *text; text++) n += *text == '\n';
    return n;
}

long notes_line_length(const char *text, long line)
{
    long n = 0;

    for (; line > 0 && *text; text++) line -= *text == '\n';
    while (text[n] && text[n] != '\n') n++;
    return n;
}

int notes_box_read(const char *text, NotesBox *box)
{
    long n[4];
    int i;

    for (i = 0; i < 4; i++) {
        while (*text == ' ') text++;
        if (*text < '0' || *text > '9') return 0;
        for (n[i] = 0; *text >= '0' && *text <= '9'; text++) {
            n[i] = 10 * n[i] + *text - '0';
            if (n[i] > NUMBER_MAX) return 0;
        }
    }
    box->left = n[0];
    box->top = n[1];
    box->width = n[2];
    box->height = n[3];
    return 1;
}

void notes_box_write(const NotesBox *box, char *text)
{
    long n[4];
    int i;

    n[0] = box->left;
    n[1] = box->top;
    n[2] = box->width;
    n[3] = box->height;
    for (i = 0; i < 4; i++) {
        long value = limit(n[i], 0, NUMBER_MAX), unit = 1;

        while (value / unit >= 10) unit *= 10;
        for (; unit; unit /= 10) *text++ = (char)('0' + value / unit % 10);
        *text++ = i < 3 ? ' ' : '\n';
    }
    *text = 0;
}
