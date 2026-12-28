/**
 * @file applist.h
 * @brief The list of installed applications, as published by AppDb.
 *
 * Plain C without Amiga headers. A list is one block of memory and never
 * changes: when something in the applications drawer changes, AppDb makes a
 * new list. Programs get lists with appdb_get() (appdb.h) and give them back
 * with appdb_release(). All strings are ISO-8859-1; a string that is missing
 * in the desktop file is NULL.
 *
 * Programs that were compiled with this header keep working with every later
 * AppDb: what is here is never removed, moved or used for something else, new
 * members are only added at the end of a structure. AppList.version tells
 * which ones there are.
 */
#ifndef APPLIST_H
#define APPLIST_H

/** Version of the interface that this header describes; it grows with each addition. */
#define APPDB_VERSION 1

/** @name Flags of an application (AppEntry.flags) */
/** @{ */
#define APPF_NODISPLAY 0x01 /**< not to be shown in menus */
#define APPF_TERMINAL  0x02 /**< needs a console window */
#define APPF_WORKBENCH 0x04 /**< always started like from its icon */
#define APPF_SHELL     0x08 /**< always started like from the Shell */
#define APPF_ARGS      0x10 /**< the command has arguments */
/** @} */

/** One application. Never copy it as a whole or make arrays of it: it may grow. */
typedef struct AppEntry {
    const char *id;             /**< name of the desktop file without ".desktop" */
    const char *name;           /**< name in the user's language */
    const char *generic_name;   /**< kind of the program, e.g. "Text editor" */
    const char *comment;        /**< short description */
    const char *icon;           /**< complete path of the icon: .info file or picture */
    const char *program;        /**< path of the program, without quotes */
    const char *command;        /**< complete AmigaDOS command line */
    const char *path;           /**< current directory for the program */
    const char *categories;     /**< categories, each followed by ';' */
    const char *task_name;      /**< StartupWMClass: name of the process that opens the windows */
    const char *window_title;   /**< X-Amiga-WindowTitle: AmigaDOS pattern for the titles */
    unsigned long flags;        /**< APPF_... */
    unsigned long quick;        /**< place in a quick launch area, from 1 on without gaps; 0: not in it */
    const char *category;       /**< the main category, never NULL: the first one in categories that is Utility,
                                     Development, Education, Game, Graphics, Network, Office, Science,
                                     AudioVideo (also for Audio and Video), System or Settings, else "Other" */
    const char *mime_types;     /**< MimeType: types of files it can open, separated by ';', as in the
                                     desktop file, e.g. "text/plain;text/html;" */
} AppEntry;

/** All applications, sorted by name. */
typedef struct AppList {
    unsigned long version;      /**< #APPDB_VERSION of the AppDb that has made the list */
    unsigned long count;        /**< number of applications */
    const AppEntry *const *entry;   /**< pointers to the applications */
} AppList;

#endif
