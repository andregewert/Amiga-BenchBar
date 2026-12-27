/**
 * @file clockstest.c
 * @brief Host test of the pictures of the clocks and their colours.
 */
#include <stdio.h>
#include <string.h>

#include "colour.h"
#include "faces.h"

static int size;    /**< width and height of the pictures */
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
    const FaceColours *c = &face_colours;
    const unsigned int hours = c->hours, minutes = c->minutes;
    unsigned int colour = 1;
    unsigned int p[32 * 32], last[32 * 32];
    int minute, i, before = -1, full, bits;

    for (size = 16; size <= 32; size += 8) {
        const int dot = size == 16 ? 9 : size == 24 ? 16 : 32;      /* pixels of a dot */

        before = -1;
        /* both rings only grow, and start again */
        for (minute = 0; minute < 24 * 60; minute++) {
            face_polar(minute / 60, minute % 60, c, size, p);
            for (i = 0; i < size * size; i++) CHECK(!p[i] || p[i] >> 24 == 255);
            if (minute % 720 == 0) CHECK(!count(p, hours));
            else CHECK(count(p, hours) >= before);
            if (minute % 60 == 0) CHECK(!count(p, minutes));
            before = count(p, hours);
        }
        face_polar(0, 59, c, size, p);
        full = count(p, minutes);
        face_polar(6, 30, c, size, p);
        CHECK(full - 2 * count(p, minutes) < size / 2 && full - 2 * count(p, minutes) > -size / 2);
        /* a quarter past: the upper right quarter, and only this */
        face_polar(3, 15, c, size, p);
        for (i = 0; i < size * size; i++)
            if (p[i] == minutes) CHECK(i / size < size / 2 && i % size >= size / 2);
        CHECK(p[size / 8 * size + size / 2] == minutes && p[(size / 2 - 1) * size + size - 1 - size / 8] == minutes);

        /* every minute has its own picture, with the same number of pixels for each bit */
        memset(last, 0, sizeof last);
        for (minute = 0; minute < 24 * 60; minute++) {
            int h = minute / 60, m = minute % 60;

            face_binary(h, m, c, size, p);
            CHECK(memcmp(p, last, size * size * sizeof *p));
            memcpy(last, p, size * size * sizeof *p);
            for (i = bits = 0; i < 4; i++) bits += (h / 10 >> i & 1) + (h % 10 >> i & 1);
            CHECK(count(p, hours) == dot * bits);
            for (i = bits = 0; i < 4; i++) bits += (m / 10 >> i & 1) + (m % 10 >> i & 1);
            CHECK(count(p, minutes) == dot * bits);
        }
    }
    CHECK(colour_parse("#12aBef", &colour) && colour == 0xFF12ABEF);
    CHECK(colour_parse("000001", &colour) && colour == 0xFF000001);
    CHECK(!colour_parse("#12345", &colour) && !colour_parse("1234567", &colour) &&
          !colour_parse("", &colour) && !colour_parse("nonee", &colour) &&
          !colour_parse("red", &colour) && colour == 0xFF000001);
    CHECK(colour_parse("None", &colour) && !colour);
    puts(failed ? "FAILED" : "all tests passed");
    return failed != 0;
}
