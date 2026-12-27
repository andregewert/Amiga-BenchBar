/**
 * @file themepath.c
 * @brief Finds the file of a theme, for BenchBar and BenchBarPrefs.
 */
#include <exec/types.h>
#include <dos/dos.h>

#include <proto/dos.h>
#include <proto/utility.h>

#include <string.h>

#include "themepath.h"

/** Room for the drawer, so that the name still fits behind it. */
#define DRAWER_SIZE ((LONG)(THEMEPATH_SIZE - THEME_SIZE - sizeof THEME_SUFFIX))

/**
 * @brief Append the name of a theme.
 * @param[in,out] path The drawer.
 * @param name The name, with or without its end.
 */
static void add_name(char *path, const char *name)
{
    static const char suffix[] = THEME_SUFFIX;
    int len;

    strcat(path, name);
    len = strlen(path) - (sizeof suffix - 1);
    if (len < 0 || Stricmp((STRPTR)path + len, (STRPTR)suffix)) strcat(path, suffix);
}

void themepath_drawer(const char *name, char *drawer)
{
    BPTR lock, dir = GetProgramDir();
    int len;

    drawer[0] = 0;
    if (strchr(name, ':') || strchr(name, '/')) return;
    /* the full path: the settings may be read by another program */
    if (dir && NameFromLock(dir, (STRPTR)drawer, DRAWER_SIZE) &&
        AddPart((STRPTR)drawer, (STRPTR)"Themes/", DRAWER_SIZE)) {
        len = strlen(drawer);
        if (*name) add_name(drawer, name);
        if ((lock = Lock((STRPTR)drawer, ACCESS_READ))) {
            UnLock(lock);
            drawer[len] = 0;
            return;
        }
    }
    strcpy(drawer, THEME_DRAWER);
}

void themepath_find(const char *name, char *path)
{
    themepath_drawer(name, path);
    add_name(path, name);
}
