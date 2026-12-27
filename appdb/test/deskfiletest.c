/**
 * @file deskfiletest.c
 * @brief Host test of the editor's portable module (changing desktop files).
 */
#include <stdio.h>
#include <string.h>

#include "deskfile.h"
#include "desktop.h"
#include "known.h"

static int failed;          /**< number of failed checks */
static char out[2048];      /**< result of the last function */

/** Check a condition and report it with its line. */
#define CHECK(c) do { if (!(c)) { printf("line %d: %s\n", __LINE__, #c); failed++; } } while (0)

/** Compare the last result with a string. */
#define OUT(s) do { if (strcmp(out, (s))) { \
    printf("line %d: \"%s\"\n", __LINE__, out); failed++; } } while (0)

/** Set a key and compare the new text. */
#define SET(t, k, v, r) do { CHECK(deskfile_set((t), (k), (v), out, sizeof out)); OUT(r); } while (0)

/** A file with everything that has to survive. */
static const char sample[] =
    "# my file\n\n[Desktop Entry]\nType=Application\nName=Clock\nName[Deutsch] = Uhr \n"
    "X-Other=1\nExec=SYS:Clock\n\n# end\n[Desktop Action new]\nName=Wrong\n";

/** @brief Find and read keys. */
static void test_get(void)
{
    static const char *const langs[] = { "fran\347ais", "deutsch" };
    char key[DESKFILE_KEY];

    deskfile_key(sample, "Name", langs, 2, key);
    CHECK(!strcmp(key, "Name[Deutsch]"));
    CHECK(deskfile_get(sample, key, out, sizeof out));
    OUT("Uhr");
    CHECK(deskfile_get(sample, "Name[deutsch]", out, sizeof out));
    deskfile_key(sample, "Name", langs, 1, key);
    CHECK(!strcmp(key, "Name"));
    CHECK(deskfile_get(sample, key, out, sizeof out));
    OUT("Clock");
    deskfile_key("[Desktop Entry]\nName[deutsch]=d\nName[FRAN\307AIS]=f\nName[deutsch]=e", "Name",
                 langs, 2, key);
    CHECK(!strcmp(key, "Name[FRAN\307AIS]"));
    CHECK(!deskfile_get(sample, "Icon", out, sizeof out));
    OUT("");
    CHECK(!deskfile_get("Name=x\n", "Name", out, sizeof out));
    CHECK(deskfile_get("[Desktop Entry]\r\nName=a\r\nName=b\\sc\\\\d\\;\\x\r\n", "Name", out, sizeof out));
    OUT("b c\\d\\;\\x");
    CHECK(deskfile_get("[Desktop Entry]\nName=abcdef", "Name", out, 4));
    OUT("abc");
}

/** @brief Change, add and remove keys. */
static void test_set(void)
{
    static const char *const values[] = {
        " a", "a ", " ", "a\tb\nc\rd", "Work:a\\b", "a\\;b;", "\\", "\\s", "\\\\;", "\344=[x]#"
    };
    char again[256], big[64];
    size_t i;

    SET(sample, "Name[deutsch]", "Zeit",
        "# my file\n\n[Desktop Entry]\nType=Application\nName=Clock\nName[deutsch]=Zeit\n"
        "X-Other=1\nExec=SYS:Clock\n\n# end\n[Desktop Action new]\nName=Wrong\n");
    SET(sample, "Icon", "a.info",
        "# my file\n\n[Desktop Entry]\nType=Application\nName=Clock\nName[Deutsch] = Uhr \n"
        "X-Other=1\nExec=SYS:Clock\nIcon=a.info\n\n# end\n[Desktop Action new]\nName=Wrong\n");
    SET(sample, "Icon", "", sample);
    SET("[Desktop Entry]\nA=1\nB=2\nA=3\nC=4", "A", "5", "[Desktop Entry]\nB=2\nA=5\nC=4");
    SET("[Desktop Entry]\nA=1\nB=2\nA=3\nC=4", "A", NULL, "[Desktop Entry]\nB=2\nC=4");
    SET("[Desktop Entry]\r\nA=1\r\n", "B", "2", "[Desktop Entry]\r\nA=1\r\nB=2\r\n");
    SET("[Desktop Entry]\nA=1", "B", "2", "[Desktop Entry]\nA=1\nB=2\n");
    SET("[Desktop Entry]", "B", "2", "[Desktop Entry]\nB=2\n");
    SET("", "B", "2", "[Desktop Entry]\nB=2\n");
    SET("[Other]\nB=1", "B", "2", "[Other]\nB=1\n[Desktop Entry]\nB=2\n");
    SET("[Desktop Entry]\nA=1\n[X]\nA=2\n[Desktop Entry]\nB=1\n", "C", "3",
        "[Desktop Entry]\nA=1\nC=3\n[X]\nA=2\n[Desktop Entry]\nB=1\n");
    SET("[Desktop Entry]\nA=1\n[X]\nA=2\n[Desktop Entry]\nA=4\n", "A", "3",
        "[Desktop Entry]\n[X]\nA=2\n[Desktop Entry]\nA=3\n");
    CHECK(!deskfile_set("[Desktop Entry]\nA=1\n", "B", "123456789", big, 24));

    /* what is written is read again, also by the parser */
    for (i = 0; i < sizeof values / sizeof *values; i++) {
        DesktopFile file;

        CHECK(deskfile_set("[Desktop Entry]\nType=Application\nExec=x\n", "Name", values[i],
                           out, sizeof out));
        CHECK(deskfile_get(out, "Name", again, sizeof again));
        /* the only loss: a backslash before "\;" cannot be told from the escape itself */
        if (!strcmp(values[i], "\\\\;")) continue;
        if (strcmp(again, values[i])) printf("value %d: \"%s\"\n", (int)i, again), failed++;
        CHECK(desktop_parse(out, NULL, 0, &file) == DESKTOP_OK && !strcmp(file.app.name, values[i]));
    }
}

/** @brief Categories, quotes and file names. */
static void test_values(void)
{
    char program[256], command[256], quoted[256];
    static const char *const paths[] = { "SYS:Clock", "Work:My Games/100% $\"x\"`\\", "a;b" };
    int nargs;
    size_t i;

    CHECK(deskfile_category("Clock;Utility;Game;") == MAIN_UTILITY);
    CHECK(deskfile_category("Video") == MAIN_MEDIA);
    CHECK(deskfile_category("") == MAIN_OTHER && deskfile_category(";Util;") == MAIN_OTHER);
    CHECK(deskfile_set_category("Clock;Utility;Game", MAIN_SYSTEM, out, sizeof out));
    OUT("System;Clock;");
    CHECK(deskfile_set_category("Audio;Player", MAIN_OTHER, out, sizeof out));
    OUT("Player;");
    CHECK(deskfile_set_category("", MAIN_MEDIA, out, sizeof out));
    OUT("AudioVideo;");
    CHECK(!deskfile_set_category("Clock;", MAIN_MEDIA, out, 12));
    CHECK(deskfile_find_category("office") == MAIN_OFFICE && deskfile_find_category("Video") == MAIN_MEDIA);
    CHECK(deskfile_find_category("INTERNET") == MAIN_NETWORK && deskfile_find_category("other") == MAIN_OTHER);
    CHECK(deskfile_find_category("sound & video") == MAIN_MEDIA);
    CHECK(deskfile_find_category("") == -1 && deskfile_find_category("Offic") == -1);
    for (i = 0; i < MAIN_COUNT; i++) CHECK(deskfile_find_category(deskfile_category_name(i)) == (int)i);
    CHECK(deskfile_make("My Test", "Work:My Apps/Test", MAIN_OFFICE, 0, out, quoted, sizeof out < sizeof quoted ? sizeof out : sizeof quoted));
    OUT("[Desktop Entry]\nType=Application\nName=My Test\nExec=\"Work:My Apps/Test\"\n"
        "TryExec=Work:My Apps/Test\nCategories=Office;\n");
    CHECK(deskfile_make("T", "Work:T", MAIN_OTHER, 1, out, quoted, sizeof out < sizeof quoted ? sizeof out : sizeof quoted));
    OUT("[Desktop Entry]\nType=Application\nName=T\nExec=Work:T\nTryExec=Work:T\nX-Amiga-Launch=Workbench\n");
    CHECK(!deskfile_make("T", "Work:T", MAIN_OTHER, 1, out, quoted, 60) && !deskfile_make("T", "W:T", 0, 0, out, quoted, 9));

    for (i = 0; i < sizeof paths / sizeof *paths; i++) {
        CHECK(deskfile_quote(paths[i], quoted, sizeof quoted));
        CHECK(desktop_exec(quoted, "", program, command, sizeof command, &nargs) == DESKTOP_OK);
        CHECK(!strcmp(program, paths[i]) && nargs == 0);
    }
    CHECK(!deskfile_quote("a b", quoted, 5));

    deskfile_name("Clock", 0, out);
    OUT("Clock.desktop");
    deskfile_name(" M\374ller: 1/2? ", 12, out);
    OUT("M\374ller 12-12.desktop");
    deskfile_name("An application with a very long name", 0, out);
    OUT("An application with a.desktop");
    CHECK(strlen(out) <= 30);
    deskfile_name("abcdefghijklmnopqrstuvwxyz", 999, out);
    OUT("abcdefghijklmnopqr-999.desktop");
    deskfile_name("abcdefghijklmnopqrstuvwxyz", 0, out);
    OUT("abcdefghijklmnopqrstuv.desktop");
    deskfile_name("#?", 0, out);
    OUT("Program.desktop");
}

/** @brief Lines of the list of known programs, ends of paths. */
static void test_known(void)
{
    char line[80], out[80];
    Known k;

    strcpy(line, " PPaint#? ; graphics;Personal Paint\r");
    CHECK(known_parse(line, &k) == KNOWN_OK && k.category == MAIN_GRAPHICS && k.depth == 0);
    CHECK(!strcmp(k.pattern, "PPaint#?") && !strcmp(k.name, "Personal Paint"));
    strcpy(line, "MUI/Demos/#?;-");
    CHECK(known_parse(line, &k) == KNOWN_OK && k.category == KNOWN_IGNORE && k.depth == 2 && !*k.name);
    strcpy(line, " ; comment");
    CHECK(known_parse(line, &k) == KNOWN_BLANK);
    strcpy(line, "\r");
    CHECK(known_parse(line, &k) == KNOWN_BLANK);
    strcpy(line, "IBrowse");
    CHECK(known_parse(line, &k) == KNOWN_FAULTY);
    strcpy(line, "IBrowse;Browser");
    CHECK(known_parse(line, &k) == KNOWN_FAULTY);
    strcpy(line, "IBrowse;Internet;IBrowse;more");
    CHECK(known_parse(line, &k) == KNOWN_FAULTY);
    strcpy(line, "Work:IBrowse;Internet");
    CHECK(known_parse(line, &k) == KNOWN_FAULTY);

    CHECK(!strcmp(known_tail("Work:Tools/MUI/MUI", 0), "MUI"));
    CHECK(!strcmp(known_tail("Work:Tools/MUI/MUI", 1), "MUI/MUI"));
    CHECK(!strcmp(known_tail("Work:Tools/MUI/MUI", 2), "Tools/MUI/MUI"));
    CHECK(!known_tail("Work:Tools/MUI/MUI", 3) && !known_tail("Work:MUI", 1));
    CHECK(!strcmp(known_tail("Work:MUI", 0), "MUI"));

    known_escape("What? (C)*;1", out);
    OUT("What'? '(C')'*?1");
}

/**
 * @brief Check all lines of a list of known programs.
 * @param file Its path.
 */
static void test_list(const char *file)
{
    FILE *f = fopen(file, "r");
    char line[256];
    Known k;
    int n = 0;

    CHECK(f != NULL);
    while (f && fgets(line, sizeof line, f)) {
        n++;
        line[strcspn(line, "\n")] = 0;
        if (known_parse(line, &k) != KNOWN_FAULTY) continue;
        printf("%s: line %d is faulty\n", file, n);
        failed = 1;
    }
    if (f) fclose(f);
}

/**
 * @brief Run all tests.
 * @param argc Number of arguments.
 * @param argv Lists of known programs to check.
 * @return 0 if all checks passed.
 */
int main(int argc, char **argv)
{
    int i;

    test_get();
    test_set();
    test_values();
    test_known();
    for (i = 1; i < argc; i++) test_list(argv[i]);
    puts(failed ? "FAILED" : "all tests passed");
    return failed != 0;
}
