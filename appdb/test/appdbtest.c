/**
 * @file appdbtest.c
 * @brief Host test of AppDb's portable modules (parser, packed list).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "desktop.h"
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

/** @brief Keys, languages, flags and errors. */
static void test_parse(void)
{
    CHECK(parse("# comment\n\n[Desktop Entry]\r\nType=Application\r\nName = Editor \n"
                "Name[Deutsch]=Schreiber\nName[italiano]=Scrittore\nComment=c\n"
                "Comment[FRAN\307AIS]=f\nIcon[deutsch=broken\nExec=Work:Ed/Ed\\s1 %f\n"
                "Path=Work:Ed\nCategories=Game;Utility;\nTerminal=true\nX-Amiga-Launch=shell\n"
                "StartupWMClass=ed\nX-Amiga-WindowTitle=Ed#?\nX-Other=1\nnonsense\n"
                "[Desktop Action new]\nName=Wrong\nExec=wrong") == DESKTOP_OK);
    SAME(file.app.name, "Schreiber");
    SAME(file.app.comment, "f");
    SAME(file.exec, "Work:Ed/Ed 1 %f");
    SAME(file.app.path, "Work:Ed");
    SAME(file.app.task_name, "ed");
    SAME(file.app.window_title, "Ed#?");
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
    CHECK(parse(BASE "X-Amiga-QuickLaunch=true\n") == DESKTOP_OK && file.app.flags == APPF_QUICK);
    CHECK(parse(BASE "X-Amiga-QuickLaunch=false\n") == DESKTOP_OK && file.app.flags == 0);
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
    char longer[600];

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
    AppNode node[5], *first = NULL;
    const AppList *l;
    void *block;
    int i;

    memset(node, 0, sizeof node);
    for (i = 0; i < 5; i++) {
        node[i].app.id = "id";
        node[i].app.name = names[i];
        node[i].app.flags = i;
        packlist_insert(&first, &node[i]);
    }
    block = malloc(packlist_size(first));
    l = packlist_write(first, block);
    CHECK(l->count == 5);
    for (i = 0; i < 5; i++) {
        SAME(l->entry[i].name, sorted[i]);
        SAME(l->entry[i].id, "id");
        CHECK(!l->entry[i].comment && l->entry[i].name != names[l->entry[i].flags]);
    }
    free(block);

    block = malloc(packlist_size(NULL));
    CHECK(packlist_write(NULL, block)->count == 0);
    free(block);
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
    test_examples(argc - 1, argv + 1);
    puts(failed ? "FAILED" : "all tests passed");
    return failed != 0;
}
