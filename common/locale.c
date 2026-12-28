/**
 * @file locale.c
 * @brief Translations through locale.library, for all programs.
 */
#include <exec/types.h>
#include <libraries/locale.h>

#include <proto/exec.h>
#include <proto/locale.h>

#include <string.h>

/** Makes messages.h define the built-in strings here. */
#define DEFINE_STRINGS
#include "locale.h"

/** Catalog version: raise it with the .ct files when strings are removed or reordered. */
#define CATALOG_VERSION 1

struct LocaleBase *LocaleBase = NULL;   /**< locale.library or NULL */
static struct Catalog *catalog;         /**< the catalog, NULL for the built-in strings */
static struct Locale *locale;           /**< the user's locale or NULL */

void locale_open(void)
{
    if (!(LocaleBase = (struct LocaleBase *)OpenLibrary((STRPTR)"locale.library", 38))) return;
    locale = OpenLocale(NULL);
    catalog = OpenCatalog(NULL, (STRPTR)CATALOG_NAME,
                          OC_BuiltInLanguage, (ULONG)"english",
                          OC_Version, CATALOG_VERSION,
                          TAG_DONE);
}

void locale_close(void)
{
    if (LocaleBase) {
        CloseCatalog(catalog);
        CloseLocale(locale);
        CloseLibrary((struct Library *)LocaleBase);
    }
    catalog = NULL;
    locale = NULL;
    LocaleBase = NULL;
}

const char *S(LONG id)
{
    const char *builtin = id >= 0 && id < MSG_COUNT ? msg_builtin[id] : "";

    if (!catalog) return builtin;
    return (const char *)GetCatalogStr(catalog, id, (STRPTR)builtin);
}

int locale_languages(const char **langs, int max)
{
    int n = 0;

    while (locale && n < max && n < 10 && locale->loc_PrefLanguages[n]) {
        langs[n] = (const char *)locale->loc_PrefLanguages[n];
        if (!strcmp(langs[n++], "english")) break;
    }
    return n;
}

const char *locale_grouping(const UBYTE **groups)
{
    static const UBYTE thousands[] = { 3, 0 };

    if (locale && locale->loc_GroupSeparator && locale->loc_Grouping) {
        *groups = locale->loc_Grouping;
        return (const char *)locale->loc_GroupSeparator;
    }
    *groups = thousands;
    return ",";
}
