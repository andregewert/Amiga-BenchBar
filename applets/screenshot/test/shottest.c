/**
 * @file shottest.c
 * @brief Host test of the portable modules of Screenshot.
 *
 * With names of files as arguments it writes pictures instead: those of the
 * symbol as PPM into the first one, an ILBM with 24 planes into the second one
 * and one with a palette into the third one, for a check with other programs.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "campic.h"
#include "ilbm.h"
#include "shots.h"

static int failed;  /**< number of failed checks */

/** Check a condition and report it with its line. */
#define CHECK(c) do { if (!(c)) { printf("line %d: %s\n", __LINE__, #c); failed++; } } while (0)

/**
 * @brief Read a number of four bytes.
 * @param p The bytes.
 * @return The number.
 */
static unsigned int get_long(const unsigned char *p)
{
    return (unsigned int)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3];
}

/**
 * @brief Unpack ByteRun1.
 * @param in The compressed bytes.
 * @param[out] out The bytes.
 * @param n Their number.
 * @return The place behind what was read, NULL if a run is too long.
 */
static const unsigned char *unpack(const unsigned char *in, unsigned char *out, long n)
{
    while (n > 0) {
        int c = *in++, count = c < 128 ? c + 1 : 257 - c;

        if (c == 128 || count > n) return NULL;
        if (c < 128) {
            memcpy(out, in, count);
            in += count;
        } else {
            memset(out, *in++, count);
        }
        out += count;
        n -= count;
    }
    return in;
}

/**
 * @brief Compress a line, unpack it and compare.
 * @param width Its width.
 * @param depth Its planes.
 * @param kind What is in it: 0 one colour, 1 noise, 2 runs of different lengths.
 */
static void check_row(long width, int depth, int kind)
{
    IlbmInfo info = { width, 1, depth, 1, 1, 0, NULL };
    int step = depth == 24 ? 3 : 1, mask = depth >= 8 ? 255 : (1 << depth) - 1;
    long bytes = (width + 15) / 16 * 2, room = ILBM_ROW_MAX(width, depth), n, i, x;
    unsigned char *in = malloc(width * step), *out = malloc(room), *planes = malloc(bytes * depth);
    const unsigned char *p = out;

    for (i = 0; i < width * step; i++)
        in[i] = mask & (kind == 0 ? 0x5A : kind == 1 ? rand() >> 5 : (i / (1 + i % 97 / 9)) * 37);
    n = ilbm_row(&info, in, out);
    CHECK(n > 0 && n <= room);
    for (i = 0; p && i < depth; i++) p = unpack(p, planes + i * bytes, bytes);
    CHECK(p == out + n);
    for (x = 0; p && x < width; x++) {
        unsigned int value = 0, want = in[x * step];

        if (step == 3) want |= in[x * 3 + 1] << 8 | in[x * 3 + 2] << 16;
        for (i = 0; i < depth; i++) value |= (unsigned int)(planes[i * bytes + x / 8] >> (7 - x % 8) & 1) << i;
        if (value != want) {
            printf("width %ld, depth %d, kind %d: pixel %ld\n", width, depth, kind, x);
            failed++;
            break;
        }
    }
    /* nothing is left behind the last pixel */
    for (i = 0; p && i < depth; i++)
        for (x = width; x < 8 * bytes; x++) CHECK(!(planes[i * bytes + x / 8] >> (7 - x % 8) & 1));
    free(in);
    free(out);
    free(planes);
}

/** @brief The lines. */
static void test_rows(void)
{
    static const int depths[] = { 1, 2, 3, 4, 5, 8, 24 };
    static const long widths[] = { 1, 7, 8, 9, 16, 17, 100, 640, 1023, 1024, 1025, 1920, ILBM_WIDTH_MAX };
    unsigned int d, w;
    int kind;

    for (d = 0; d < sizeof depths / sizeof *depths; d++)
        for (w = 0; w < sizeof widths / sizeof *widths; w++)
            for (kind = 0; kind < 3; kind++) check_row(widths[w], depths[d], kind);
}

/** @brief The header. */
static void test_header(void)
{
    unsigned char out[ILBM_HEADER_MAX], palette[768];
    IlbmInfo info = { 640, 256, 2, 22, 44, 0x29000, palette };
    long n;

    memset(palette, 7, sizeof palette);
    n = ilbm_header(&info, 0, out);
    CHECK(n == 12 + 28 + 8 + 12 + 12 + 8);
    CHECK(ilbm_header(&info, 1001, out) == n);
    CHECK(!memcmp(out, "FORM", 4) && !memcmp(out + 8, "ILBMBMHD", 8) && get_long(out + 16) == 20);
    CHECK(get_long(out + 4) == n - 8 + 1002);           /* with the byte that makes it even */
    CHECK(get_long(out + 20) == (640u << 16 | 256) && out[28] == 2 && out[30] == 1);
    CHECK(out[34] == 22 && out[35] == 44);
    CHECK(!memcmp(out + 40, "CMAP", 4) && get_long(out + 44) == 12 && out[48] == 7);
    CHECK(!memcmp(out + 60, "CAMG", 4) && get_long(out + 68) == 0x29000);
    CHECK(!memcmp(out + 72, "BODY", 4) && get_long(out + 76) == 1001);
    info.depth = 8;
    CHECK(ilbm_header(&info, 0, out) <= ILBM_HEADER_MAX);
    info.depth = 24;
    info.mode = 0;
    CHECK(ilbm_header(&info, 0, out) == 12 + 28 + 8);
}

/** @brief The names. */
static void test_names(void)
{
    char name[SHOT_NAME];
    long n;

    shot_name(1, name);
    CHECK(!strcmp(name, "Screenshot-001.iff"));
    shot_name(12345, name);
    CHECK(!strcmp(name, "Screenshot-12345.iff"));
    for (n = 1; n < 5000; n += 7) {
        shot_name(n, name);
        CHECK(shot_number(name) == n);
    }
    CHECK(shot_number("SCREENSHOT-020.IFF") == 20);
    CHECK(!shot_number("") && !shot_number("Screenshot-") && !shot_number("Screenshot-.iff"));
    CHECK(!shot_number("Screenshot-001.iff.info") && !shot_number("Screenshot-1x.iff"));
    CHECK(!shot_number("Screenshot-99999999999999999999.iff"));
}

/** @brief The area. */
static void test_box(void)
{
    ShotBox b;

    shot_box(10, 20, 12, 25, 640, 256, &b);
    CHECK(b.left == 10 && b.top == 20 && b.width == 3 && b.height == 6);
    shot_box(12, 25, 10, 20, 640, 256, &b);
    CHECK(b.left == 10 && b.top == 20 && b.width == 3 && b.height == 6);
    shot_box(-5, -5, 1000, 1000, 640, 256, &b);
    CHECK(b.left == 0 && b.top == 0 && b.width == 640 && b.height == 256);
    shot_box(700, 5, 800, 5, 640, 256, &b);
    CHECK(b.left == 639 && b.width == 1 && b.top == 5 && b.height == 1);
    shot_box(-9, -9, -3, -3, 640, 256, &b);
    CHECK(b.left == 0 && b.width == 1 && b.height == 1);
}

/** @brief The symbol: opaque or nothing, and each lamp looks different. */
static void test_picture(void)
{
    static unsigned int p[4][32 * 32];
    int size, lamp, i;

    for (size = 16; size <= 32; size += 8) {
        for (lamp = 0; lamp < 4; lamp++) {
            camera_picture(lamp, size, p[lamp]);
            for (i = 0; i < size * size; i++) CHECK(!p[lamp][i] || p[lamp][i] >> 24 == 255);
            for (i = 0; i < lamp; i++) CHECK(memcmp(p[i], p[lamp], size * size * sizeof **p));
        }
    }
}

/**
 * @brief Write the pictures of the symbol, enlarged.
 * @param path The file.
 */
static void write_symbols(const char *path)
{
    static unsigned int p[32 * 32];
    FILE *f = fopen(path, "wb");
    int size, lamp, x, y;

    fprintf(f, "P6 %d %d 255\n", 4 * 32 * 6, 3 * 32 * 6);
    for (size = 16; size <= 32; size += 8) {
        for (y = 0; y < 32 * 6; y++) {
            for (lamp = 0; lamp < 4; lamp++) {
                camera_picture(lamp, size, p);
                for (x = 0; x < 32 * 6; x++) {
                    unsigned int c = x / 6 < size && y / 6 < size ? p[y / 6 * size + x / 6] : 0;

                    if (!c) c = 0xC0C0C0;
                    fputc(c >> 16 & 255, f);
                    fputc(c >> 8 & 255, f);
                    fputc(c & 255, f);
                }
            }
        }
    }
    fclose(f);
}

/**
 * @brief Write an ILBM: red to the right, green downwards, blue in stripes.
 * @param path The file.
 * @param depth 24, or 8 for shades of red.
 */
static void write_ilbm(const char *path, int depth)
{
    static unsigned char palette[768], row[301 * 3], out[ILBM_ROW_MAX(301, 24)], header[ILBM_HEADER_MAX];
    IlbmInfo info = { 301, 200, depth, 1, 1, 0, palette };
    FILE *f = fopen(path, "wb");
    long body = 0, n, x, y;

    for (x = 0; x < 256; x++) palette[3 * x] = x;
    fwrite(header, 1, ilbm_header(&info, 0, header), f);
    for (y = 0; y < info.height; y++) {
        for (x = 0; x < info.width; x++) {
            if (depth == 24) {
                row[3 * x] = x * 255 / 300;
                row[3 * x + 1] = y;
                row[3 * x + 2] = x / 20 % 2 * 255;
            } else {
                row[x] = x * 255 / 300;
            }
        }
        n = ilbm_row(&info, row, out);
        fwrite(out, 1, n, f);
        body += n;
    }
    if (body & 1) fputc(0, f);
    n = ilbm_header(&info, body, header);
    rewind(f);
    fwrite(header, 1, n, f);
    fclose(f);
}

/**
 * @brief Run the tests, or write pictures.
 * @param argc Number of arguments.
 * @param argv The names of the files.
 * @return 0 if everything is right.
 */
int main(int argc, char **argv)
{
    if (argc == 4) {
        write_symbols(argv[1]);
        write_ilbm(argv[2], 24);
        write_ilbm(argv[3], 8);
        return 0;
    }
    test_rows();
    test_header();
    test_names();
    test_box();
    test_picture();
    if (!failed) puts("all tests passed");
    return failed != 0;
}
