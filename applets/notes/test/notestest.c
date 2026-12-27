/**
 * @file notestest.c
 * @brief Host test of the portable modules of Notes.
 */
#include <stdio.h>
#include <string.h>

#include "notepic.h"
#include "notes.h"

static int failed;  /**< number of failed checks */

/** Check a condition and report it with its line. */
#define CHECK(c) do { if (!(c)) { printf("line %d: %s\n", __LINE__, #c); failed++; } } while (0)

/** @brief The end of the text. */
static void test_length(void)
{
    CHECK(notes_length("") == 0 && notes_length("\n\r\n") == 0);
    CHECK(notes_length("a") == 1 && notes_length("a\n") == 1 && notes_length("\na \n\n") == 3);
}

/** @brief The lines. */
static void test_lines(void)
{
    static const char text[] = "one\n\nthree";

    CHECK(notes_line_ends("") == 0 && notes_line_ends(text) == 2 && notes_line_ends("\n") == 1);
    CHECK(notes_line_length(text, 0) == 3 && notes_line_length(text, 1) == 0);
    CHECK(notes_line_length(text, 2) == 5 && notes_line_length(text, 3) == 0);
    CHECK(notes_line_length("", 0) == 0);
}

/** @brief The place of the window: on the screen and beside the bar. */
static void test_place(void)
{
    static const int screens[][2] = { { 640, 200 }, { 640, 256 }, { 1920, 1080 }, { 320, 200 } };
    static const NotesBox saved = { 5000, 5000, 400, 5000 };
    NotesBox symbol, area, box;
    int i, width, at_top;

    for (i = 0; i < 4; i++) {
        int w = screens[i][0], h = screens[i][1];

        for (width = 10; width < 2000; width += 70) {
            for (at_top = 0; at_top < 2; at_top++) {
                symbol.left = w - 60;
                symbol.top = at_top ? 0 : h - 20;
                symbol.width = 16;
                symbol.height = 20;
                notes_area(&symbol, w, h, &area);
                CHECK(area.height == h - 20 && area.top == (at_top ? 20 : 0) && area.width == w);
                box.width = width;
                box.height = width / 2;
                notes_attach(&box, &symbol, &area);
                CHECK(box.left >= 0 && box.width >= 80 && box.height >= 50 && box.left + box.width <= w);
                if (at_top) CHECK(box.top == 20 && box.top + box.height <= h);
                else CHECK(box.top >= 0 && box.top + box.height == h - 20);
                box = saved;                /* on a larger screen */
                notes_fit(&box, &area);
                CHECK(box.left + box.width == w && box.top == area.top && box.height == area.height);
            }
        }
    }
    symbol.left = 500;
    symbol.top = 1060;
    notes_area(&symbol, 1920, 1080, &area);
    box.width = 320;
    box.height = 112;
    notes_attach(&box, &symbol, &area);
    CHECK(box.width == 320 && box.height == 112 && box.left == 196 && box.top == 948);
    box.left = 7;                           /* already in the area: stays */
    box.top = 9;
    notes_fit(&box, &area);
    CHECK(box.left == 7 && box.top == 9 && box.width == 320 && box.height == 112);
}

/** @brief Sizing at the edges that are not at the symbol. */
static void test_size(void)
{
    static const NotesBox above = { 0, 0, 640, 236 }, below = { 0, 20, 640, 236 };
    NotesBox box = { 300, 100, 200, 136 };

    notes_size(&box, &above, 250, -1);
    CHECK(box.left == 250 && box.width == 250 && box.top == 100 && box.height == 136);
    notes_size(&box, &above, -1, 60);
    CHECK(box.left == 250 && box.width == 250 && box.top == 60 && box.height == 176);
    notes_size(&box, &above, 639, 255);     /* not smaller than the minimum */
    CHECK(box.left == 420 && box.width == 80 && box.top == 186 && box.height == 50);
    notes_size(&box, &above, 0, 0);
    CHECK(box.left == 0 && box.width == 500 && box.top == 0 && box.height == 236);
    box.top = 20;
    box.height = 100;
    notes_size(&box, &below, -1, 199);
    CHECK(box.top == 20 && box.height == 180);
    notes_size(&box, &below, -1, 5);
    CHECK(box.top == 20 && box.height == 50);
    notes_size(&box, &below, -1, 5000);
    CHECK(box.top == 20 && box.height == 236);
}

/** @brief The place as a text. */
static void test_text(void)
{
    static const NotesBox boxes[] = { { 0, 0, 0, 0 }, { 5, 10, 320, 99999 }, { 99999, 99999, 99999, 99999 } };
    char text[NOTES_BOX_TEXT];
    NotesBox box;
    int i;

    for (i = 0; i < 3; i++) {
        notes_box_write(&boxes[i], text);
        CHECK(strlen(text) < sizeof text && notes_box_read(text, &box) && !memcmp(&box, &boxes[i], sizeof box));
    }
    notes_box_write(&boxes[1], text);
    CHECK(!strcmp(text, "5 10 320 99999\n"));
    CHECK(!notes_box_read("", &box) && !notes_box_read("1 2 3", &box) && !notes_box_read("1 2 -3 4", &box));
    CHECK(!notes_box_read("1 2 3 99999999999999999999", &box));
}

/** @brief The pictures: opaque or transparent, and the writing makes a difference. */
static void test_picture(void)
{
    unsigned int blank[32 * 32], written[32 * 32];
    int size, i, other;

    for (size = 16; size <= 32; size += 8) {
        note_picture(0, size, blank);
        note_picture(1, size, written);
        for (i = other = 0; i < size * size; i++) {
            CHECK(!written[i] || written[i] >> 24 == 0xFF);
            CHECK(!blank[i] == !written[i]);
            if (blank[i] != written[i]) other++;
        }
        CHECK(other > size);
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
            note_picture(k & 1, size, p);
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
    test_length();
    test_lines();
    test_place();
    test_size();
    test_text();
    test_picture();
    if (!failed) puts("all tests passed");
    return failed != 0;
}
