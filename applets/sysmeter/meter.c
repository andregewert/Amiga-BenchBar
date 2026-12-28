/**
 * @file meter.c
 * @brief Picture and text of SysMeter (portable).
 */
#include <string.h>

#include "meter.h"

#define MB_FROM    10240                /**< from this size on (KB) memory is given in MB */

const MeterColours meter_colours = {
    0xFF60F080, 0xFFFF5048, 0xFF60D0FF, 0xFFFFD040, 0xFF505060, 0xFF101018
};

/**
 * @brief The used part of a kind of memory.
 * @param free What is free (KB).
 * @param total All of it (KB), not 0.
 * @return Percent.
 */
static int used(unsigned long free, unsigned long total)
{
    if (free >= total) return 0;
    /* no overflow with much memory */
    return total < 0x1000000 ? (int)((total - free) * 100 / total) : (int)((total - free) / (total / 100));
}

/**
 * @brief Draw a bar.
 * @param out The picture.
 * @param size Its width and height.
 * @param x Left edge of the bar.
 * @param width Its width.
 * @param percent Its value.
 * @param on Its colour.
 * @param off Colour of the rest.
 */
static void draw_bar(unsigned int *out, int size, int x, int width, int percent, unsigned int on,
                     unsigned int off)
{
    int edge = size / 16, height = size - 2 * edge, full = (percent * height + 50) / 100, y, i;

    for (y = 0; y < height; y++) {
        for (i = 0; i < width; i++)
            out[(size - 1 - edge - y) * size + x + i] = y < full ? on : off;
    }
}

void meter_draw(const MeterValues *v, const MeterColours *c, int size, unsigned int *out)
{
    int bars = v->fast_total ? 3 : 2, edge = size / 16, gap = size < 24 && bars == 3 ? 1 : 2;
    int width = (size - 2 * edge - (bars - 1) * gap) / bars, step = width + gap, i;

    for (i = 0; i < size * size; i++) out[i] = c->ground;
    draw_bar(out, size, edge, width, v->cpu, v->cpu >= METER_HIGH ? c->high : c->cpu, c->off);
    draw_bar(out, size, edge + step, width, v->chip_total ? used(v->chip_free, v->chip_total) : 0, c->chip,
             c->off);
    if (bars == 3)
        draw_bar(out, size, edge + 2 * step, width, used(v->fast_free, v->fast_total), c->fast, c->off);
}

/** Text that is being written. */
typedef struct Text {
    const MeterNumbers *numbers;    /**< how to write numbers */
    char *next;     /**< place for the next character */
    int room;       /**< characters that still fit, without the NUL */
} Text;

/**
 * @brief Append a character.
 * @param t The text.
 * @param c The character.
 */
static void put(Text *t, char c)
{
    if (t->room <= 0) return;
    *t->next++ = c;
    t->room--;
}

/**
 * @brief Append a text.
 * @param t The text.
 * @param s What to append.
 */
static void put_text(Text *t, const char *s)
{
    while (*s) put(t, *s++);
}

/**
 * @brief Append a number.
 * @param t The text.
 * @param n The number.
 */
static void put_number(Text *t, unsigned long n)
{
    char digits[64], *d = digits + sizeof digits - 1;
    const char *separator = t->numbers->separator;
    const unsigned char *group = t->numbers->groups;
    int length = strlen(separator), size = *group, count = 0;

    *d = 0;
    do {
        /* 0 at the beginning or 255: no (more) groups; 24 are enough for all digits */
        if (size && size != 255 && count == size && d - digits > length + 24) {
            d -= length;
            memcpy(d, separator, length);
            count = 0;
            if (group[1]) size = *++group;
        }
        *--d = '0' + n % 10;
        count++;
    } while (n /= 10);
    put_text(t, d);
}

/**
 * @brief Append the text for a kind of memory.
 * @param t The text.
 * @param name Its name, with a comma before it.
 * @param pattern See meter_describe().
 * @param free What is free (KB).
 * @param total All of it (KB).
 */
static void put_memory(Text *t, const char *name, const char *pattern, unsigned long free, unsigned long total)
{
    int mb = total >= MB_FROM;

    put_text(t, name);
    for (; *pattern; pattern++) {
        if (pattern[0] == '%' && pattern[1] == '1') {
            put_number(t, mb ? free / 1024 : free);
            pattern++;
        } else if (pattern[0] == '%' && pattern[1] == '2') {
            /* the system keeps a bit of it for itself */
            put_number(t, mb ? (total + 512) / 1024 : total);
            put_text(t, mb ? " MB" : " KB");
            pattern++;
        } else {
            put(t, *pattern);
        }
    }
}

void meter_describe(const MeterValues *v, const char *pattern, const MeterNumbers *numbers, char *out,
                    int size)
{
    Text t;

    t.numbers = numbers;
    t.next = out;
    t.room = size - 1;
    put_text(&t, "CPU ");
    put_number(&t, v->cpu);
    put_text(&t, " %");
    if (v->chip_total) put_memory(&t, ", Chip ", pattern, v->chip_free, v->chip_total);
    if (v->fast_total) put_memory(&t, ", Fast ", pattern, v->fast_free, v->fast_total);
    *t.next = 0;
}
