/**
 * @file appdbtest.c
 * @brief Host test of AppDb's portable modules (parser, packed list).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "desktop.h"
#include "lookup.h"
#include "packlist.h"

static int failed;  /**< number of failed checks */

/** Check a condition and report it with its line. */
#define CHECK(c) do { if (!(c)) { printf("line %d: %s\n", __LINE__, #c); failed++; } } while (0)

/** Compare two strings, either may be NULL. */
#define SAME(a, b) CHECK((a) && !strcmp((a), (b)))

static const char *const langs[] = { "deutsch", "fran\347ais" };    /**< the user's languages */
static char text[4096];     /**< the file being parsed */
static DesktopFile file;    /**< the result */

/**
 * @brief Parse a text with the languages above.
 * @param s The text.
 * @return Result of desktop_parse().
 */
static DesktopError parse(const char *s)
{
    strcpy(text, s);
    return desktop_parse(text, langs, 2, &file);
}

/** A minimal valid file, for further keys. */
#define BASE "[Desktop Entry]\nType=Application\nName=x\nExec=x\n"

/**
 * @brief Parse a file with a position in the quick launch area.
 * @param value The position.
 * @return What the parser makes of it.
 */
static unsigned long position(const char *value)
{
    char t[200];

    sprintf(t, "%sX-Amiga-QuickLaunch=true\nX-Amiga-QuickLaunchPosition=%s\n", BASE, value);
    return parse(t) == DESKTOP_OK ? file.app.quick : 0;
}

/** @brief Keys, languages, flags and errors. */
static void test_parse(void)
{
    CHECK(parse("# comment\n\n[Desktop Entry]\r\nType=Application\r\nName = Editor \n"
                "Name[Deutsch]=Schreiber\nName[italiano]=Scrittore\nComment=c\n"
                "Comment[FRAN\307AIS]=f\nIcon[deutsch=broken\nExec=Work:Ed/Ed\\s1 %f\n"
                "Path=Work:Ed\nCategories=Game;Utility;\nTerminal=true\nX-Amiga-Launch=shell\n"
                "StartupWMClass=ed\nMimeType=text/plain;text/html;\nX-Amiga-WindowTitle=Ed#?\nX-Other=1\nnonsense\n"
                "[Desktop Action new]\nName=Wrong\nExec=wrong") == DESKTOP_OK);
    SAME(file.app.name, "Schreiber");
    SAME(file.app.comment, "f");
    SAME(file.exec, "Work:Ed/Ed 1 %f");
    SAME(file.app.path, "Work:Ed");
    SAME(file.app.task_name, "ed");
    SAME(file.app.window_title, "Ed#?");
    SAME(file.app.mime_types, "text/plain;text/html;");
    CHECK(!file.app.icon && !file.app.generic_name && !file.try_exec);
    CHECK(file.app.flags == (APPF_TERMINAL | APPF_SHELL));
    CHECK(desktop_has(file.app.categories, "Utility"));
    CHECK(!desktop_has(file.app.categories, "Util") && !desktop_has(NULL, "x"));

    /* the better language wins, whatever the order */
    CHECK(parse("[Desktop Entry]\nType=Application\nExec=a\nName[deutsch]=d\n"
                "Name[fran\347ais]=f\nName=e\n") == DESKTOP_OK);
    SAME(file.app.name, "d");

    CHECK(parse("") == DESKTOP_NOGROUP);
    CHECK(parse("Type=Application\nName=x\nExec=x") == DESKTOP_NOGROUP);
    CHECK(parse("[Desktop Entry]\nName=x\nExec=x") == DESKTOP_NOKEY);
    CHECK(parse("[Desktop Entry]\nType=Application\nName=x\nExec=\n") == DESKTOP_NOKEY);
    CHECK(parse("[Desktop Entry]\nType=Application\nName[deutsch]=x\nExec=x") == DESKTOP_OK);
    CHECK(parse("[Desktop Entry]\nType=Link\nName=x\nURL=x") == DESKTOP_IGNORE);
    CHECK(parse("[Desktop Entry]\nType=Application\nHidden=true") == DESKTOP_IGNORE);
    CHECK(parse(BASE "OnlyShowIn=KDE;\n") == DESKTOP_OK && file.app.flags == APPF_NODISPLAY);
    CHECK(parse(BASE "OnlyShowIn=KDE;Amiga;\n") == DESKTOP_OK && !file.app.flags);
    CHECK(parse(BASE "NotShowIn=Amiga\n") == DESKTOP_OK && file.app.flags == APPF_NODISPLAY);
    CHECK(parse(BASE "X-Amiga-QuickLaunch=true\n") == DESKTOP_OK && file.app.quick == QUICK_LAST);
    CHECK(parse(BASE "X-Amiga-QuickLaunch=false\nX-Amiga-QuickLaunchPosition=2\n") == DESKTOP_OK &&
          !file.app.quick);
    CHECK(position("7") == 7 && position("0") == QUICK_LAST && position("-1") == QUICK_LAST);
    CHECK(position("99999999999999999999") == QUICK_LAST && position("") == QUICK_LAST);
    CHECK(parse(BASE "NoDisplay=true\n") == DESKTOP_OK && file.app.flags == APPF_NODISPLAY);
}

/**
 * @brief Check one value of Exec.
 * @param exec The value.
 * @param program Expected program, NULL if the value is wrong.
 * @param command Expected command line.
 * @param args Expected number of arguments.
 */
static void check_exec(const char *exec, const char *program, const char *command, int args)
{
    char p[64], c[64];
    int n = -1;
    DesktopError e = desktop_exec(exec, "My App", p, c, sizeof c, &n);

    if (!program ? e != DESKTOP_BADEXEC
                 : e != DESKTOP_OK || strcmp(p, program) || strcmp(c, command) || n != args) {
        printf("exec <%s>: %d <%s> <%s> %d\n", exec, e, p, c, n);
        failed++;
    }
}

/** @brief Quotes, field codes and limits of Exec. */
static void test_exec(void)
{
    char longer[600], line[24] = "ed a";

    CHECK(desktop_append(line, sizeof line, "Work:x") && !strcmp(line, "ed a Work:x"));
    CHECK(desktop_append(line, sizeof line, "RAM:b *c") && !strcmp(line, "ed a Work:x \"RAM:b **c\""));
    CHECK(!desktop_append(line, sizeof line, "d"));
    check_exec("SYS:Utilities/Clock", "SYS:Utilities/Clock", "SYS:Utilities/Clock", 0);
    check_exec("  ed  a   b ", "ed", "ed a b", 2);
    check_exec("\"Work:My Prog/Ed\" \"a b\"", "Work:My Prog/Ed", "\"Work:My Prog/Ed\" \"a b\"", 2 - 1);
    check_exec("ed %f %U --x=%% %c", "ed", "ed --x=% \"My App\"", 2);
    check_exec("ed \"a \\\"q\\\" \\\\ *\"", "ed", "ed \"a *\"q*\" \\ **\"", 1);
    check_exec("ed \"\"", "ed", "ed \"\"", 1);
    check_exec("ed a;b", "ed", "ed \"a;b\"", 1);
    check_exec("ed %x", NULL, NULL, 0);
    check_exec("ed %", NULL, NULL, 0);
    check_exec("\"ed", NULL, NULL, 0);
    check_exec("%f", NULL, NULL, 0);
    check_exec("", NULL, NULL, 0);
    memset(longer, 'x', sizeof longer);
    longer[sizeof longer - 1] = 0;
    check_exec(longer, NULL, NULL, 0);
    longer[64] = 0;
    check_exec(longer, NULL, NULL, 0);
}

/** @brief Order and content of the packed list. */
static void test_pack(void)
{
    static const char *const names[] = { "Zoo", "\326l", "apfel", "Olm", "Ofen" };
    static const char *const sorted[] = { "apfel", "Ofen", "\326l", "Olm", "Zoo" };
    static const char *const categories[] = { "Clock;Game;Utility;", NULL, "Video", "Graphics", "Unknown;" };
    static const char *const category[] = { "AudioVideo", "Other", "Other", "Graphics", "Game" };
    AppNode node[5], *first = NULL;
    const AppList *l;
    void *block;
    int i;

    memset(node, 0, sizeof node);
    for (i = 0; i < 5; i++) {
        node[i].app.id = "id";
        node[i].app.name = names[i];
        node[i].app.flags = i;
        node[i].app.categories = categories[i];
        node[i].app.mime_types = i == 3 ? "image/png;" : NULL;
        packlist_insert(&first, &node[i]);
    }
    block = malloc(packlist_size(first));
    l = packlist_write(first, block);
    CHECK(l->count == 5 && l->version == APPDB_VERSION);
    for (i = 0; i < 5; i++) {
        SAME(l->entry[i]->name, sorted[i]);
        SAME(l->entry[i]->id, "id");
        SAME(l->entry[i]->category, category[i]);
        if (i == 3) SAME(l->entry[i]->mime_types, "image/png;");
        else CHECK(!l->entry[i]->mime_types);
        CHECK(!l->entry[i]->comment && l->entry[i]->name != names[l->entry[i]->flags]);
    }
    free(block);

    block = malloc(packlist_size(NULL));
    CHECK(packlist_write(NULL, block)->count == 0);
    free(block);
}

/** @brief Places in the quick launch area and changing them. */
static void test_quick(void)
{
    /* sorted by name; positions of the files and the places they become */
    static const unsigned long position[] = { QUICK_LAST, 5, 0, 5, 1, QUICK_LAST };
    static const unsigned long place[] = { 4, 2, 0, 3, 1, 5 };
    static const char *const names[] = { "a", "b", "c", "d", "e", "f" };
    AppNode node[6], *first = NULL;
    const AppList *l;
    void *block;
    short o[6];
    int i;

    memset(node, 0, sizeof node);
    for (i = 0; i < 6; i++) {
        node[i].app.id = node[i].app.name = names[i];
        node[i].app.quick = position[i];
        packlist_insert(&first, &node[i]);
    }
    block = malloc(packlist_size(first));
    l = packlist_write(first, block);
    for (i = 0; i < 6; i++) CHECK(l->entry[i]->quick == place[i]);

    /* the order is e b d a f */
    CHECK(packlist_order(l, 1, 1, o, 6) == 5 && o[0] == 1 && o[1] == 4 && o[2] == 3 && o[4] == 5);
    CHECK(packlist_order(l, 1, 3, o, 6) == 5 && o[0] == 4 && o[1] == 3 && o[2] == 1 && o[3] == 0);
    CHECK(packlist_order(l, 1, 2, o, 6) == 5 && o[0] == 4 && o[1] == 1 && o[2] == 3);
    CHECK(packlist_order(l, 4, 99, o, 6) == 5 && o[0] == 1 && o[4] == 4);
    CHECK(packlist_order(l, 5, 5, o, 6) == 5 && o[4] == 5 && o[3] == 0);
    CHECK(packlist_order(l, 3, 0, o, 6) == 4 && o[1] == 1 && o[2] == 0 && o[3] == 5);
    CHECK(packlist_order(l, 2, 0, o, 6) == 5);
    CHECK(packlist_order(l, 2, 1, o, 6) == 6 && o[0] == 2 && o[5] == 5);
    CHECK(packlist_order(l, 2, 6, o, 6) == 6 && o[5] == 2);
    CHECK(packlist_order(l, 2, 6, o, 5) == -1 && packlist_order(l, 2, 1, o, 5) == -1);
    free(block);
}

/** @brief Applications by name and category (AppRun). */
static void test_lookup(void)
{
    static const AppEntry e[3] = {
        { .id = "Calc", .name = "Rechner", .categories = "Utility;Office;" },
        { .id = "Clock", .name = "\334hr" },
        { .id = "Rechner", .name = "Calc", .categories = "Game" }
    };
    static const AppEntry *const entries[3] = { &e[0], &e[1], &e[2] };
    AppList l = { APPDB_VERSION, 3, entries }, none = { APPDB_VERSION, 0, NULL };

    CHECK(lookup_name(&l, "calc") == &e[0] && lookup_name(&l, "RECHNER") == &e[2]);
    CHECK(lookup_name(&l, "\374HR") == &e[1]);
    CHECK(!lookup_name(&l, "Cal") && !lookup_name(&l, "") && !lookup_name(&none, "Calc"));
    CHECK(lookup_category(&e[0], "utility") && lookup_category(&e[0], "OFFICE"));
    CHECK(!lookup_category(&e[0], "Util") && !lookup_category(&e[0], "") &&
          !lookup_category(&e[0], "Utility;Office"));
    CHECK(!lookup_category(&e[1], "Utility") && lookup_category(&e[2], "Game"));
}

/**
 * @brief Parse the example files.
 * @param count Number of files.
 * @param names Their names.
 */
static void test_examples(int count, char **names)
{
    char p[256], c[256];
    int n;

    while (count--) {
        FILE *f = fopen(*names, "rb");
        size_t len = f ? fread(text, 1, sizeof text - 1, f) : 0;

        if (f) fclose(f);
        text[len] = 0;
        if (desktop_parse(text, langs, 2, &file) != DESKTOP_OK ||
            desktop_exec(file.exec, file.app.name, p, c, sizeof c, &n) != DESKTOP_OK) {
            printf("bad example %s\n", *names);
            failed++;
        }
        names++;
    }
}

/**
 * @brief Run all tests.
 * @param argc Number of arguments.
 * @param argv Desktop files that have to be valid.
 * @return 0 if all checks passed.
 */
int main(int argc, char **argv)
{
    test_parse();
    test_exec();
    test_pack();
    test_quick();
    test_lookup();
    test_examples(argc - 1, argv + 1);
    puts(failed ? "FAILED" : "all tests passed");
    return failed != 0;
}
