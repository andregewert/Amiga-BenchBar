/**
 * @file cliptest.c
 * @brief Host test of the portable modules of ClipHistory.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "clippic.h"
#include "clips.h"
#include "label.h"

static int failed;  /**< number of failed checks */

/** Check a condition and report it with its line. */
#define CHECK(c) do { if (!(c)) { printf("line %d: %s\n", __LINE__, #c); failed++; } } while (0)

/**
 * @brief Add a text to the list, like the applet.
 * @param c The list.
 * @param text The text.
 * @return Whether something had to be freed.
 */
static int add(Clips *c, const char *text)
{
    size_t n = strlen(text);
    char *copy = malloc(n ? n : 1), *old;

    memcpy(copy, text, n);
    old = clips_add(c, copy, n);
    free(old);
    return old != NULL;
}

/** @brief Text to file and back, damaged and foreign files. */
static void test_file(void)
{
    static const char mixed[] = "CSET\0\0\0\3abc\0CHRS\0\0\0\3one\0CHRS\0\0\0\4 twoCHRS\0\0\1\0!?";
    char file[64], data[64];
    long n;

    for (n = 0; n < 9; n++) {
        long size = clip_size(n), follows;

        clip_pack("12345678", n, file);
        CHECK(!(size & 1));
        follows = clip_follows((unsigned char *)file);
        CHECK(follows == size - CLIP_HEADER);
        memcpy(data, file + CLIP_HEADER, follows);
        CHECK(clip_unpack(data, follows) == n && !memcmp(data, "12345678", n));
    }
    memcpy(data, mixed, sizeof mixed - 1);
    CHECK(clip_unpack(data, sizeof mixed - 1) == 9 && !memcmp(data, "one two!?", 9));
    CHECK(clip_unpack(data, 0) == 0 && clip_unpack(data, 7) == 0);

    clip_pack("x", 1, file);
    file[4] = 1;                            /* far too long */
    CHECK(clip_follows((unsigned char *)file) == -1);
    file[4] = (char)0xFF;
    CHECK(clip_follows((unsigned char *)file) == -1);
    memcpy(file, "FORM\0\0\0\2FTXT", 12);
    CHECK(clip_follows((unsigned char *)file) == -1);
    memcpy(file, "FORM\0\0\0\4FTXT", 12);
    CHECK(clip_follows((unsigned char *)file) == 0);
    memcpy(file, "FORM\0\0\0\4ILBM", 12);
    CHECK(clip_follows((unsigned char *)file) == -1);
}

/** @brief The labels. */
static void test_label(void)
{
    char label[CLIP_LABEL], text[60];
    int n;

    CHECK(!label_make(" \n\t\0\240", 5, label, CLIP_LABEL) && !*label);
    CHECK(label_make("\n  a \t\r\n b\xE4 \n", 13, label, CLIP_LABEL) && !strcmp(label, "a b\xE4"));
    memset(text, 'x', sizeof text);
    for (n = 1; n < 60; n++) {
        CHECK(label_make(text, n, label, CLIP_LABEL) && strlen(label) == (size_t)(n < CLIP_LABEL ? n : CLIP_LABEL - 1));
        CHECK(!strcmp(label + strlen(label) - 1, n < CLIP_LABEL ? "x" : "."));
    }
    text[35] = ' ';                         /* no space before the dots */
    CHECK(label_make(text, 60, label, CLIP_LABEL) && !strcmp(label + 33, "xx..."));
    memset(text + 39, '\n', 21);            /* nothing more to see */
    CHECK(label_make(text, 60, label, CLIP_LABEL) && strlen(label) == 39 && label[38] == 'x');
}

/** @brief Order, limit and numbers of the list. */
static void test_list(void)
{
    static const char *const names[] = { "a", "b", "c", "d", "e", "f", "g" };
    Clips c;
    int i;

    memset(&c, 0, sizeof c);
    CHECK(add(&c, " \n") && c.count == 0);
    CHECK(add(&c, "") && c.count == 0);
    for (i = 0; i < CLIPS_MAX; i++) CHECK(!add(&c, names[i]) && c.count == i + 1);
    CHECK(c.clip[0].number == 6 && c.clip[5].number == 1);
    CHECK(add(&c, "c") && c.count == CLIPS_MAX);            /* moves to the front */
    CHECK(c.clip[0].number == 3 && c.clip[1].number == 6 && c.clip[3].number == 4 && c.clip[4].number == 2);
    CHECK(add(&c, "g") && c.count == CLIPS_MAX && c.clip[0].number == 7);
    CHECK(!clips_find(&c, 1) && !clips_find(&c, 0) && clips_find(&c, 7) == &c.clip[0]);
    CHECK(!strcmp(clips_find(&c, 2)->label, "b") && clips_find(&c, 2)->length == 1);
    for (i = 0; i < CLIPS_MAX; i++) {
        char *text = clips_drop(&c);

        CHECK(text);
        free(text);
    }
    CHECK(!clips_drop(&c) && c.count == 0);
    CHECK(!add(&c, "a") && c.clip[0].number == 8);
    free(clips_drop(&c));
}

/** @brief The pictures: opaque or transparent, and the writing makes a difference. */
static void test_picture(void)
{
    unsigned int blank[32 * 32], written[32 * 32];
    int size, i, other;

    for (size = 16; size <= 32; size += 8) {
        clip_picture(0, size, blank);
        clip_picture(1, size, written);
        for (i = other = 0; i < size * size; i++) {
            CHECK(!written[i] || written[i] >> 24 == 0xFF);
            CHECK(!blank[i] == !written[i]);
            if (blank[i] != written[i]) other++;
        }
        CHECK(other > size);
        CHECK(!written[0] && written[size * size / 2 + size / 2]);
    }
}

/**
 * @brief Run all tests, or with an argument write the pictures as PPM files.
 * @param argc Number of arguments.
 * @param argv The argument: beginning of the names of the files.
 * @return 0 if all checks passed.
 */
int main(int argc, char **argv)
{
    if (argc > 1) {
        unsigned int p[32 * 32];
        char name[256];
        int k, i;

        for (k = 0; k < 6; k++) {
            int size = 16 + k / 2 * 8;
            FILE *f;

            snprintf(name, sizeof name, "%s%d.ppm", argv[1], k);
            if (!(f = fopen(name, "wb"))) return 1;
            clip_picture(k & 1, size, p);
            fprintf(f, "P6 %d %d 255\n", size, size);
            for (i = 0; i < size * size; i++) {
                unsigned int c = p[i] ? p[i] : 0xC0C0C0;

                fputc(c >> 16 & 255, f);
                fputc(c >> 8 & 255, f);
                fputc(c & 255, f);
            }
            fclose(f);
        }
        return 0;
    }
    test_file();
    test_label();
    test_list();
    test_picture();
    if (!failed) puts("all tests passed");
    return failed != 0;
}
