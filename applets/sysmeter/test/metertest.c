/**
 * @file metertest.c
 * @brief Host test of the picture and the text of SysMeter.
 */
#include <stdio.h>
#include <string.h>

#include "meter.h"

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

    for (i = 0; i < METER_SIZE * METER_SIZE; i++) n += p[i] == colour;
    return n;
}

/**
 * @brief Run the tests.
 * @return 0 if all checks passed.
 */
int main(void)
{
    const MeterColours *c = &meter_colours;
    unsigned int p[METER_SIZE * METER_SIZE];
    MeterValues v = { 50, 1016, 2032, 0, 65536 };
    char text[80], small[12];
    int i;

    meter_draw(&v, c, p);
    CHECK(count(p, c->cpu) == 4 * 7 && count(p, c->chip) == 4 * 7 && count(p, c->fast) == 4 * 14);
    CHECK(count(p, c->off) == 2 * 4 * 7 && !count(p, c->high));
    for (i = 0; i < METER_SIZE; i++) CHECK(p[i] == c->ground && p[i * METER_SIZE] == c->ground &&
                                           p[i * METER_SIZE + METER_SIZE - 1] == c->ground);
    meter_describe(&v, "%1 of %2 free", text, sizeof text);
    CHECK(!strcmp(text, "CPU 50 %, Chip 1016 of 2032 KB free, Fast 0 of 64 MB free"));

    v.cpu = 100;
    v.fast_free = 509997;
    v.fast_total = 524288;
    meter_draw(&v, c, p);
    CHECK(count(p, c->high) == 4 * 14 && !count(p, c->cpu) && !count(p, c->fast));
    meter_describe(&v, "%1 von %2 frei", text, sizeof text);
    CHECK(!strcmp(text, "CPU 100 %, Chip 1016 von 2032 KB frei, Fast 498 von 512 MB frei"));
    meter_describe(&v, "%1 von %2 frei", small, sizeof small);
    CHECK(!strcmp(small, "CPU 100 %, "));

    /* no fast memory: two wider bars */
    v.cpu = 0;
    v.fast_free = v.fast_total = 0;
    meter_draw(&v, c, p);
    CHECK(count(p, c->chip) == 6 * 7 && count(p, c->off) == 6 * 14 + 6 * 7);
    for (i = 0; i < METER_SIZE; i++) CHECK(p[i * METER_SIZE + METER_SIZE - 1] == c->ground);
    meter_describe(&v, "%1 of %2 free", text, sizeof text);
    CHECK(!strcmp(text, "CPU 0 %, Chip 1016 of 2032 KB free"));

    /* 4 GB (KB numbers of 32 bits must not overflow), and more free than there is */
    v.fast_total = 4194304;
    v.fast_free = 1048576;
    v.chip_free = 5000;
    meter_draw(&v, c, p);
    CHECK(count(p, c->fast) == 4 * 11 && !count(p, c->chip));
    puts(failed ? "FAILED" : "all tests passed");
    return failed != 0;
}
