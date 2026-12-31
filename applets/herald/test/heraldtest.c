/**
 * @file heraldtest.c
 * @brief Host test of the portable part of HeraldCenter.
 *
 * With the name of a file it also writes all pictures into it (PPM).
 */
#include <stdio.h>
#include <string.h>

#include "bubble.h"

static int failed;  /**< number of failed checks */

/** Check a condition and report it with its line. */
#define CHECK(c) do { if (!(c)) { printf("line %d: %s\n", __LINE__, #c); failed++; } } while (0)

/**
 * @brief Write the pictures in all sizes on a grey ground.
 * @param name The file.
 */
static void show(const char *name)
{
    static unsigned int pixels[32 * 32];
    static unsigned char sheet[3 * 34][13 * 34][3];
    FILE *f = fopen(name, "wb");
    int s, i, k;

    memset(sheet, 0xAA, sizeof sheet);
    for (s = 0; s < 3; s++) {
        for (i = 0; i < 12; i++) {
            int size = 16 + 8 * s;

            bubble_picture(i - 1, size, pixels);
            for (k = 0; k < size * size; k++) {
                unsigned char *p = sheet[34 * s + 1 + k / size][34 * i + 1 + k % size];

                if (!pixels[k]) continue;
                p[0] = pixels[k] >> 16;
                p[1] = pixels[k] >> 8;
                p[2] = pixels[k];
            }
        }
    }
    if (!f) return;
    fprintf(f, "P6 %d %d 255\n", 13 * 34, 3 * 34);
    fwrite(sheet, 1, sizeof sheet, f);
    fclose(f);
}

/**
 * @brief Run all tests.
 * @param argc Number of arguments.
 * @param argv The arguments.
 * @return 0 if all checks passed.
 */
int main(int argc, char **argv)
{
    static unsigned int pixels[12][32 * 32 + 1];
    int size, i, k;

    CHECK(bubble_number("0") == 0 && bubble_number("7") == 7 && bubble_number("120") == 120);
    CHECK(bubble_number("99999999999999") == 9999);
    CHECK(!bubble_number(NULL) && !bubble_number("") && !bubble_number("ERROR: UNDEFINED ERROR") && !bubble_number("-1"));
    for (size = 16; size <= 32; size += 8) {
        for (i = 0; i < 12; i++) {
            pixels[i][size * size] = 1;
            bubble_picture(i - 1, size, pixels[i]);
            CHECK(pixels[i][size * size] == 1);
            for (k = 0; k < size * size; k++) CHECK(!pixels[i][k] || pixels[i][k] >> 24 == 255);
            for (k = 0; k < i; k++) CHECK(memcmp(pixels[i], pixels[k], size * size * sizeof *pixels[i]));
        }
        bubble_picture(9999, size, pixels[0]);
        CHECK(!memcmp(pixels[0], pixels[11], size * size * sizeof *pixels[0]));
    }
    if (argc > 1) show(argv[1]);
    puts(failed ? "FAILED" : "all tests passed");
    return failed != 0;
}
