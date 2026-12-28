/**
 * @file metertest.c
 * @brief Host test of the picture and the text of SysMeter.
 */
#include <stdio.h>
#include <string.h>

#include "meter.h"

static int size = 16;   /**< width and height of the picture */
static int failed;  /**< number of failed checks */

/** Check a condition and report it if it does not hold. */
#define CHECK(x) do { if (!(x)) { printf("line %d: %s\n", __LINE__, #x); failed++; } } while (0)

/**
 * @brief Count the pixels of a colour.
 * @param p The picture.
 * @param colour The colour.
 * @return Their number.
 */
static int count(const unsigned int *p, unsigned int colour)
{
    int i, n = 0;

    for (i = 0; i < size * size; i++) n += p[i] == colour;
    return n;
}

/**
 * @brief Run the tests.
 * @return 0 if all checks passed.
 */
int main(void)
{
    static const unsigned char threes[] = { 3, 0 }, india[] = { 3, 2, 0 }, once[] = { 3, 255 }, never[] = { 0 };
    static const MeterNumbers english = { ",", threes }, german = { ".", threes };
    MeterNumbers numbers = { ",", india };
    const MeterColours *c = &meter_colours;
    unsigned int p[32 * 32];
    MeterValues v = { 50, 1016, 2032, 0, 65536 };
    char text[80], small[12];
    int i;

    meter_draw(&v, c, size, p);
    CHECK(count(p, c->cpu) == 4 * 7 && count(p, c->chip) == 4 * 7 && count(p, c->fast) == 4 * 14);
    CHECK(count(p, c->off) == 2 * 4 * 7 && !count(p, c->high));
    for (i = 0; i < size; i++) CHECK(p[i] == c->ground && p[i * size] == c->ground &&
                                           p[i * size + size - 1] == c->ground);
    meter_describe(&v, "%1 of %2 free", &english, text, sizeof text);
    CHECK(!strcmp(text, "CPU 50 %, Chip 1,016 of 2,032 KB free, Fast 0 of 64 MB free"));

    v.cpu = 100;
    v.fast_free = 509997;
    v.fast_total = 524288;
    meter_draw(&v, c, size, p);
    CHECK(count(p, c->high) == 4 * 14 && !count(p, c->cpu) && !count(p, c->fast));
    meter_describe(&v, "%1 von %2 frei", &german, text, sizeof text);
    CHECK(!strcmp(text, "CPU 100 %, Chip 1.016 von 2.032 KB frei, Fast 498 von 512 MB frei"));
    meter_describe(&v, "%1 von %2 frei", &german, small, sizeof small);
    CHECK(!strcmp(small, "CPU 100 %, "));

    /* no fast memory: two wider bars */
    v.cpu = 0;
    v.fast_free = v.fast_total = 0;
    meter_draw(&v, c, size, p);
    CHECK(count(p, c->chip) == 6 * 7 && count(p, c->off) == 6 * 14 + 6 * 7);
    for (i = 0; i < size; i++) CHECK(p[i * size + size - 1] == c->ground);
    meter_describe(&v, "%1 of %2 free", &english, text, sizeof text);
    CHECK(!strcmp(text, "CPU 0 %, Chip 1,016 of 2,032 KB free"));

    /* 4 GB (KB numbers of 32 bits must not overflow), and more free than there is */
    v.fast_total = 4194304;
    v.fast_free = 1048576;
    v.chip_free = 5000;
    meter_draw(&v, c, size, p);
    CHECK(count(p, c->fast) == 4 * 11 && !count(p, c->chip));

    /* the larger ones: columns of 6 * 22 and 8 * 28 pixels, or two of 10 and 13 */
    v.cpu = 50;
    size = 24;
    meter_draw(&v, c, size, p);
    CHECK(count(p, c->cpu) == 6 * 11 && count(p, c->ground) == 24 * 24 - 3 * 6 * 22);
    size = 32;
    meter_draw(&v, c, size, p);
    CHECK(count(p, c->cpu) == 8 * 14 && count(p, c->ground) == 32 * 32 - 3 * 8 * 28);
    v.fast_total = 0;
    meter_draw(&v, c, size, p);
    CHECK(count(p, c->cpu) == 13 * 14 && count(p, c->ground) == 32 * 32 - 2 * 13 * 28);

    /* other ways to group the digits; the total is in MB: 4294967295 / 1024 */
    v.cpu = 0;
    v.chip_free = 999;
    v.chip_total = 1000;
    v.fast_free = 1024;
    v.fast_total = 4294967295UL - 512 * 1024UL;
    meter_describe(&v, "%1/%2", &numbers, text, sizeof text);
    CHECK(!strcmp(text, "CPU 0 %, Chip 999/1,000 KB, Fast 1/41,93,792 MB"));
    numbers.groups = once;
    meter_describe(&v, "%1/%2", &numbers, text, sizeof text);
    CHECK(!strcmp(text, "CPU 0 %, Chip 999/1,000 KB, Fast 1/4193,792 MB"));
    numbers.groups = never;
    meter_describe(&v, "%1/%2", &numbers, text, sizeof text);
    CHECK(!strcmp(text, "CPU 0 %, Chip 999/1000 KB, Fast 1/4193792 MB"));
    puts(failed ? "FAILED" : "all tests passed");
    return failed != 0;
}
