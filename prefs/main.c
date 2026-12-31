/**
 * @file main.c
 * @brief BenchBarPrefs: window for the settings of BenchBar.
 *
 * A ReAction window. "Use" writes the settings file in ENV:, "Save" also the
 * one in ENVARC:. BenchBar watches the file, so both programs do not have to
 * know each other. Five pages with tabs keep the window low enough for small
 * screens. A second start brings the open window to the front.
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
 */
#include <exec/types.h>
#include <exec/ports.h>
#include <dos/dos.h>
#include <intuition/intuition.h>
#include <intuition/gadgetclass.h>
#include <classes/window.h>
#include <gadgets/button.h>
#include <gadgets/checkbox.h>
#include <gadgets/chooser.h>
#include <gadgets/clicktab.h>
#include <gadgets/getfile.h>
#include <gadgets/getfont.h>
#include <gadgets/integer.h>
#include <gadgets/layout.h>
#include <gadgets/listbrowser.h>
#include <gadgets/string.h>
#include <images/bevel.h>
#include <images/label.h>
#include <libraries/commodities.h>

#include <proto/button.h>
#include <proto/checkbox.h>
#include <proto/chooser.h>
#include <proto/clicktab.h>
#include <proto/commodities.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/getfile.h>
#include <proto/getfont.h>
#include <proto/integer.h>
#include <proto/intuition.h>
#include <proto/label.h>
#include <proto/layout.h>
#include <proto/listbrowser.h>
#include <proto/string.h>
#include <proto/utility.h>
#include <proto/window.h>
#include <clib/alib_protos.h>

#include <string.h>

#include "about.h"
#include "finder.h"
#include "locale.h"
#include "prefsfile.h"
#include "save.h"
#include "settings.h"
#include "themepath.h"
#include "toolwin.h"

#define APPNAME      "BenchBarPrefs"        /**< name of the program */
#define VERSION_TEXT "1.0 (29.12.2026)"     /**< version for $VER */

#define PAGE_SIDE    8      /**< space left and right inside a page */
#define PAGE_TOPBOT  6      /**< space above and below inside a page */
#define ROW_SPACING  4      /**< space between the rows of a page */
#define AREA_SPACING 6      /**< space between window border, pages and buttons */
#define PAGES        5      /**< number of pages */
#define KEY_ESC      27     /**< character of Esc */

/** The choices for the width of the bar. */
enum BarKind {
    BAR_AS_THEME,   /**< as the theme suggests */
    BAR_AUTOMATIC,  /**< as wide as the content */
    BAR_OWN         /**< percent of the screen */
};

/** What the choice for the font offers. */
enum FontChoice {
    FONT_AS_THEME,  /**< as the theme suggests */
    FONT_SCREEN,    /**< that of the screen */
    FONT_OWN        /**< the chosen one */
};

/** Stack of the program (the Workbench may give only 4 KB, too little for ReAction). */
unsigned long __stack = 32768;

struct IntuitionBase *IntuitionBase = NULL; /**< intuition.library */
struct Library *WindowBase = NULL;          /**< window.class */
struct Library *LayoutBase = NULL;          /**< layout.gadget */
struct Library *ButtonBase = NULL;          /**< button.gadget */
struct Library *CheckBoxBase = NULL;        /**< checkbox.gadget */
struct Library *ChooserBase = NULL;         /**< chooser.gadget */
struct Library *ClickTabBase = NULL;        /**< clicktab.gadget */
struct Library *GetFileBase = NULL;         /**< getfile.gadget */
struct Library *GetFontBase = NULL;         /**< getfont.gadget */
struct Library *IntegerBase = NULL;         /**< integer.gadget */
struct Library *ListBrowserBase = NULL;     /**< listbrowser.gadget */
struct Library *SpaceBase = NULL;           /**< space.gadget */
struct Library *StringBase = NULL;          /**< string.gadget */
struct Library *CxBase = NULL;              /**< commodities.library or NULL */
struct Library *LabelBase = NULL;           /**< label.image */

/** Version string for the Version command. */
static const char verstag[] __attribute__((used)) = "$VER: " APPNAME " " VERSION_TEXT;

/** The classes. */
static const struct {
    struct Library **base;  /**< where its base is */
    const char *name;       /**< name of the class */
    ULONG version;          /**< smallest version */
} classes[] = {
    { &WindowBase,   "window.class", 44 },
    { &LayoutBase,   "gadgets/layout.gadget", 44 },
    { &ButtonBase,   "gadgets/button.gadget", 44 },
    { &CheckBoxBase, "gadgets/checkbox.gadget", 44 },
    { &ChooserBase,  "gadgets/chooser.gadget", 45 },    /* CHOOSER_LabelArray */
    { &ClickTabBase, "gadgets/clicktab.gadget", 44 },
    { &GetFileBase,  "gadgets/getfile.gadget", 44 },
    { &GetFontBase,  "gadgets/getfont.gadget", 44 },
    { &IntegerBase,  "gadgets/integer.gadget", 44 },
    { &ListBrowserBase, "gadgets/listbrowser.gadget", 44 },
    { &SpaceBase,    "gadgets/space.gadget", 44 },
    { &StringBase,   "gadgets/string.gadget", 44 },
    { &LabelBase,    "images/label.image", 44 }
};
#define CLASS_COUNT (sizeof classes / sizeof *classes)  /**< number of classes */

/** The gadgets that can be operated. */
enum GadgetId {
    ID_ONTOP = 1,   /**< always in front */
    ID_AUTOHIDE,    /**< hide automatically */
    ID_INTERVAL,    /**< interval */
    ID_WIDTH,       /**< width of the buttons */
    ID_WIDTHKIND,   /**< whose width of the buttons */
    ID_FONTKIND,    /**< which font */
    ID_FONT,        /**< choose the font */
    ID_THEMEKIND,   /**< with a theme or not */
    ID_THEME,       /**< choose the theme */
    ID_HINTS,       /**< hints */
    ID_QUICK,       /**< quick launch */
    ID_SYMBOLS,     /**< symbols of other programs */
    ID_APPLETS,     /**< list of the applets */
    ID_UP,          /**< move the applet up */
    ID_DOWN,        /**< move the applet down */
    ID_OPTIONS,     /**< edit the tooltypes of the applet */
    ID_PROGRAMS,    /**< icons of unknown programs */
    ID_ATTENTION,   /**< windows that need attention */
    ID_CONTENT,     /**< what the buttons show */
    ID_GROUPING,    /**< when windows share a button */
    ID_BARWIDTH,    /**< width of the bar */
    ID_BARKIND,     /**< whose width and place of the bar */
    ID_POSITION,    /**< place of a narrower bar */
    ID_MENUICONS,   /**< icons in the menu */
    ID_RECENT,      /**< recent applications in the menu */
    ID_COUNT,       /**< their number */
    ID_KEY,         /**< key of the menu */
    ID_WINDOWKEY,   /**< key for the next window */
    ID_SWITCHER,    /**< that key shows all windows */
    ID_CLOCK,       /**< clock */
    ID_DATE,        /**< date in the clock */
    ID_SAVE,        /**< Save */
    ID_USE,         /**< Use */
    ID_CANCEL       /**< Cancel */
};

static struct MsgPort port;     /**< public port, finds a running program */
static BOOL port_added;         /**< whether the port is in the system list */
static struct Window *win;      /**< the window, while it is open */
static struct List tabs;        /**< the tabs, nodes of clicktab.gadget */
static Object *pages;           /**< the pages, page.gadget */
static Object *on_top;          /**< checkbox: always in front */
static Object *auto_hide;       /**< checkbox: hide automatically */
static Object *interval;        /**< number: interval */
static Object *button_width;    /**< number: width of the buttons, disabled with the next one */
static Object *width_kind;      /**< choice: this width like the theme or an own one */
static Object *content;         /**< choice: what the buttons show */
static Object *grouping;        /**< choice: when windows share a button */
static Object *bar_width;       /**< number: width of the bar in percent, disabled with the next one */
static Object *bar_kind;        /**< choice: width and place of the bar like the theme or own ones */
static Object *bar_position;    /**< choice: place of a narrower bar, disabled as the width */
static Object *font_kind;       /**< choice: enum FontChoice */
static Object *font;            /**< the font, disabled without own font */
static Object *theme_kind;      /**< choice: with a theme or not */
static Object *theme;           /**< file of the theme, disabled without one */
static Object *hints;           /**< checkbox: hints */
static Object *quick;           /**< choice: where the quick launch buttons are */
static Object *program_icons;   /**< checkbox: icons of unknown programs */
static Object *attention;       /**< checkbox: windows that need attention */
static Object *symbols;         /**< checkbox: symbols of other programs */
static Object *applet_list;     /**< list of the applets, with checkboxes */
static Object *up;              /**< button: move the applet up, disabled if that is not possible */
static Object *down;            /**< button: the same downwards */
static Object *options;         /**< button: edit its tooltypes, disabled without a file */
static struct List nodes;       /**< the lines of the list; they point to the names in #applets */
static AppletList applets;      /**< the applets as the list shows them */
static AppletList files;        /**< those that are there */
static Object *menu_icons;      /**< choice: icons in the menu */
static Object *recent;          /**< checkbox: recent applications in the menu */
static Object *recent_count;    /**< number: how many, disabled without them */
static Object *menu_key;        /**< text: key of the menu */
static Object *switcher;        /**< checkbox: this key shows all windows to choose from */
static Object *window_key;      /**< text: key for the next window */
static Object *clock_on;        /**< checkbox: clock */
static Object *clock_date;      /**< checkbox: date in the clock, disabled without clock */

/**
 * @brief Show an error in a requester.
 * @param text Number of the text, which has a %s.
 * @param detail The string for it.
 */
static void error(LONG text, const char *detail)
{
    struct EasyStruct es = { sizeof es, 0, (STRPTR)APPNAME, NULL, NULL };

    es.es_TextFormat = (STRPTR)S(text);
    es.es_GadgetFormat = (STRPTR)S(MSG_OK);
    if (IntuitionBase) EasyRequestArgs(win, &es, NULL, (APTR)&detail);
}

/**
 * @brief Register the public port, or ask a running program to show itself.
 * @return TRUE if this is the only one.
 */
static BOOL single_instance(void)
{
    struct MsgPort *other;

    port.mp_Node.ln_Type = NT_MSGPORT;
    port.mp_Node.ln_Name = (char *)APPNAME;
    port.mp_Flags = PA_IGNORE;
    port.mp_SigTask = FindTask(NULL);
    Forbid();
    if ((other = FindPort((STRPTR)APPNAME))) {
        Signal(other->mp_SigTask, SIGBREAKF_CTRL_F);
    } else {
        AddPort(&port);
        port_added = TRUE;
    }
    Permit();
    return port_added;
}

/**
 * @brief Open the libraries and classes.
 * @return FALSE if one is missing (a requester was shown).
 */
static BOOL open_classes(void)
{
    ULONG i;

    if (!(IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 39)))
        return FALSE;
    for (i = 0; i < CLASS_COUNT; i++) {
        if (!(*classes[i].base = OpenLibrary((STRPTR)classes[i].name, classes[i].version))) {
            error(MSG_ERR_CLASS, classes[i].name);
            return FALSE;
        }
    }
    CxBase = OpenLibrary((STRPTR)"commodities.library", 37);
    return TRUE;
}

/** @brief Close what open_classes() opened. */
static void close_classes(void)
{
    ULONG i;

    for (i = 0; i < CLASS_COUNT; i++) {
        if (*classes[i].base) CloseLibrary(*classes[i].base);
    }
    if (CxBase) CloseLibrary(CxBase);
    if (IntuitionBase) CloseLibrary((struct Library *)IntuitionBase);
}

/**
 * @brief Make a checkbox.
 * @param id Its enum GadgetId.
 * @param text Number of its text.
 * @param on Whether it is checked.
 * @return The gadget or NULL.
 */
static Object *checkbox(ULONG id, LONG text, BOOL on)
{
    return NewObject(CHECKBOX_GetClass(), NULL,
        GA_ID, id,
        GA_RelVerify, TRUE,
        GA_TabCycle, TRUE,
        GA_Text, (ULONG)S(text),
        CHECKBOX_Checked, on,
        TAG_DONE);
}

/**
 * @brief Make a gadget for a number.
 * @param id Its enum GadgetId.
 * @param value The number.
 * @param min The smallest one.
 * @param max The largest one.
 * @param step What the arrows change.
 * @return The gadget or NULL.
 */
static Object *integer(ULONG id, LONG value, LONG min, LONG max, LONG step)
{
    return NewObject(INTEGER_GetClass(), NULL,
        GA_ID, id,
        GA_RelVerify, TRUE,
        GA_TabCycle, TRUE,
        INTEGER_Number, value,
        INTEGER_Minimum, min,
        INTEGER_Maximum, max,
        INTEGER_SkipVal, step,
        INTEGER_Arrows, TRUE,
        INTEGER_MaxChars, 5,
        TAG_DONE);
}

/**
 * @brief Make a gadget for one of several texts.
 * @param id Its enum GadgetId.
 * @param labels The texts, NULL at the end; they have to stay.
 * @param selected The one that is chosen.
 * @return The gadget or NULL.
 */
static Object *chooser(ULONG id, STRPTR *labels, LONG selected)
{
    return NewObject(CHOOSER_GetClass(), NULL,
        GA_ID, id,
        GA_RelVerify, TRUE,
        GA_TabCycle, TRUE,
        CHOOSER_PopUp, TRUE,
        CHOOSER_LabelArray, (ULONG)labels,
        CHOOSER_Selected, selected,
        TAG_DONE);
}

/**
 * @brief Make a gadget for a switch that may be left to the theme.
 * @param id Its enum GadgetId.
 * @param value The setting: 1, 0 or #SETTING_THEME.
 * @return The gadget or NULL; see get_switch().
 */
static Object *theme_switch(ULONG id, int value)
{
    static STRPTR labels[4];

    labels[0] = (STRPTR)S(MSG_AS_THEME);
    labels[1] = (STRPTR)S(MSG_YES);
    labels[2] = (STRPTR)S(MSG_NO);
    return chooser(id, labels, value == SETTING_THEME ? 0 : value ? 1 : 2);
}

/**
 * @brief Make a gadget that leaves a number to the theme or not.
 * @param id Its enum GadgetId.
 * @param own Whether the user has a number of their own.
 * @return The gadget or NULL; 1 is selected for an own number.
 */
static Object *number_kind(ULONG id, BOOL own)
{
    static STRPTR labels[3];

    labels[0] = (STRPTR)S(MSG_AS_THEME);
    labels[1] = (STRPTR)S(MSG_OWN_VALUE);
    return chooser(id, labels, own != 0);
}

/**
 * @brief Make the gadget that says how the width of the bar is chosen.
 * @param width The setting.
 * @return The gadget or NULL; its choices are enum BarKind.
 */
static Object *bar_choice(int width)
{
    static STRPTR labels[4];

    labels[BAR_AS_THEME] = (STRPTR)S(MSG_AS_THEME);
    labels[BAR_AUTOMATIC] = (STRPTR)S(MSG_AUTOMATIC);
    labels[BAR_OWN] = (STRPTR)S(MSG_OWN_VALUE);
    return chooser(ID_BARKIND, labels, width == SETTING_THEME ? BAR_AS_THEME :
                                       width == BAR_WIDTH_AUTO ? BAR_AUTOMATIC : BAR_OWN);
}

/**
 * @brief Put two gadgets into a row, both with half of its width.
 *
 * As all rows are divided like this, their gadgets are below each other.
 *
 * @param left The left one.
 * @param right The right one.
 * @return The group or NULL.
 */
static Object *halves(Object *left, Object *right)
{
    return NewObject(LAYOUT_GetClass(), NULL,
        LAYOUT_Orientation, LAYOUT_ORIENT_HORIZ,
        LAYOUT_EvenSize, TRUE,
        LAYOUT_AddChild, (ULONG)left,
        LAYOUT_AddChild, (ULONG)right,
        TAG_DONE);
}

/**
 * @brief Make a gadget for the description of a key.
 * @param id Its enum GadgetId.
 * @param key The description.
 * @return The gadget or NULL.
 */
static Object *key_field(ULONG id, const char *key)
{
    return NewObject(STRING_GetClass(), NULL,
        GA_ID, id,
        GA_RelVerify, TRUE,
        GA_TabCycle, TRUE,
        STRINGA_TextVal, (ULONG)key,
        STRINGA_MaxChars, HOTKEY_SIZE,
        STRINGA_MinVisible, 16,
        TAG_DONE);
}

/**
 * @brief Make a button as wide as its text.
 * @param id Its enum GadgetId.
 * @param text Number of its text.
 * @return The gadget or NULL.
 */
static Object *button(ULONG id, LONG text)
{
    return NewObject(BUTTON_GetClass(), NULL,
        GA_ID, id,
        GA_RelVerify, TRUE,
        GA_TabCycle, TRUE,
        GA_Text, (ULONG)S(text),
        BUTTON_TextPadding, TRUE,
        TAG_DONE);
}

/**
 * @brief Make the label of a gadget.
 * @param text Number of its text.
 * @return The image or NULL.
 */
static Object *label(LONG text)
{
    return NewObject(LABEL_GetClass(), NULL, LABEL_Text, (ULONG)S(text), TAG_DONE);
}

/**
 * @brief Make an empty group that takes the remaining room.
 * @return The group or NULL.
 */
static Object *filler(void)
{
    return NewObject(LAYOUT_GetClass(), NULL, TAG_DONE);
}

/** Tags of a page: a vertical group with space around it. */
#define PAGE_GROUP \
    LAYOUT_Orientation, LAYOUT_ORIENT_VERT, LAYOUT_SpaceOuter, TRUE, \
    LAYOUT_LeftSpacing, PAGE_SIDE, LAYOUT_RightSpacing, PAGE_SIDE, \
    LAYOUT_TopSpacing, PAGE_TOPBOT, LAYOUT_BottomSpacing, PAGE_TOPBOT, \
    LAYOUT_InnerSpacing, ROW_SPACING

/** Tags of a row of a page: a gadget that keeps its height. */
#define ROW(gadget) \
    LAYOUT_AddChild, (ULONG)(gadget), CHILD_WeightedHeight, 0

/** The same with the number of the text to the left of it. */
#define LABELLED_ROW(gadget, text) \
    LAYOUT_AddChild, (ULONG)(gadget), CHILD_Label, (ULONG)label(text), CHILD_WeightedHeight, 0

/** @brief Free the tabs; the gadget must not exist any more. */
static void free_tabs(void)
{
    struct Node *node;

    if (!tabs.lh_Head) return;      /* never made */
    while ((node = RemHead(&tabs))) FreeClickTabNode(node);
}

/**
 * @brief Collect the applets.
 *
 * First those of the setting in their order, then the others that are there.
 * One without a file is only kept while it is switched on.
 *
 * @param setting The setting.
 */
static void collect_applets(const char *setting)
{
    AppletList chosen;
    int i;

    find_applets(&files);
    applets_read(setting, &chosen);
    applets.count = 0;
    for (i = 0; i < chosen.count; i++) {
        const Applet *a = &chosen.applet[i];

        if (a->on || applets_find(&files, a->name) >= 0) applets_add(&applets, a->name, a->on);
    }
    for (i = 0; i < files.count; i++) applets_add(&applets, files.applet[i].name, 0);
}

/** @brief Free the lines of the list, which must not have them any more. */
static void free_nodes(void)
{
    if (nodes.lh_Head) FreeListBrowserList(&nodes);
    NewList(&nodes);
}

/** @brief Make the lines of the list for the #applets. */
static void make_nodes(void)
{
    struct Node *n;
    int i;

    free_nodes();
    for (i = 0; i < applets.count; i++) {
        const Applet *a = &applets.applet[i];
        BOOL there = applets_find(&files, a->name) >= 0;

        n = AllocListBrowserNode(2,
            LBNA_CheckBox, TRUE,
            LBNA_Checked, a->on,
            LBNA_Column, 0, LBNCA_Text, (ULONG)a->name,
            LBNA_Column, 1, LBNCA_Text, (ULONG)(there ? "" : S(MSG_NOTFOUND)),
            TAG_DONE);
        if (n) AddTail(&nodes, n);
    }
    if (applets.count) return;
    n = AllocListBrowserNode(2,
        LBNA_Column, 0, LBNCA_Text, (ULONG)S(MSG_NOAPPLETS),
        LBNA_Column, 1, LBNCA_Text, (ULONG)"",
        TAG_DONE);
    if (n) AddTail(&nodes, n);
}

/** @brief Take over which applets are checked; the gadget changes that itself. */
static void read_checks(void)
{
    struct Node *n;
    int i = 0;

    for (n = nodes.lh_Head; n->ln_Succ && i < applets.count; n = n->ln_Succ, i++) {
        ULONG on = 0;

        GetListBrowserNodeAttrs(n, LBNA_Checked, (ULONG)&on, TAG_DONE);
        applets.applet[i].on = on != 0;
    }
}

/**
 * @brief Make the list of the applets.
 * @return The gadget or NULL; see free_nodes().
 */
static Object *applet_field(void)
{
    static struct ColumnInfo columns[] = {
        { 65, NULL, 0 }, { 35, NULL, 0 }, { -1, (STRPTR)~0, ~0UL }
    };

    return NewObject(LISTBROWSER_GetClass(), NULL,
        GA_ID, ID_APPLETS,
        GA_RelVerify, TRUE,
        GA_TabCycle, TRUE,
        LISTBROWSER_ColumnInfo, (ULONG)columns,
        LISTBROWSER_Labels, (ULONG)&nodes,
        LISTBROWSER_ShowSelected, TRUE,
        LISTBROWSER_Selected, -1,
        LISTBROWSER_MinVisible, 5,
        TAG_DONE);
}

/**
 * @brief Make the gadget with the tabs, which shows the #pages.
 * @return The gadget or NULL; see free_tabs().
 */
static Object *tab_gadget(void)
{
    static const LONG names[PAGES] = { MSG_PAGE_LOOK, MSG_GROUP_BAR, MSG_GROUP_MENU, MSG_PAGE_APPLETS,
                                       MSG_PAGE_ABOUT };
    struct Node *node;
    LONG i;

    NewList(&tabs);
    for (i = 0; i < PAGES; i++) {
        node = AllocClickTabNode(TNA_Text, (ULONG)S(names[i]), TNA_Number, i, TAG_DONE);
        if (!node) return NULL;
        AddTail(&tabs, node);
    }
    return NewObject(CLICKTAB_GetClass(), NULL,
        GA_RelVerify, TRUE,
        CLICKTAB_Labels, (ULONG)&tabs,
        CLICKTAB_Current, 0,
        CLICKTAB_PageGroup, (ULONG)pages,
        TAG_DONE);
}

/**
 * @brief Find out which font a setting means.
 * @param setting The setting.
 * @return enum FontChoice.
 */
static LONG font_choice(const char *setting)
{
    if (!Stricmp((STRPTR)setting, (STRPTR)FONT_THEME)) return FONT_AS_THEME;
    return *setting ? FONT_OWN : FONT_SCREEN;
}

/**
 * @brief Make the gadget for choosing the font.
 * @param setting The setting; without a font it starts with that of the screen.
 * @return The gadget or NULL.
 */
static Object *font_field(const char *setting)
{
    static char name[FONT_SIZE + 8];
    struct TextAttr attr;
    struct Screen *screen = NULL;
    Object *o;

    attr.ta_Name = (STRPTR)name;
    attr.ta_Style = FS_NORMAL;
    attr.ta_Flags = 0;
    if (!(attr.ta_YSize = settings_font(setting, name, sizeof name))) {
        if (!(screen = LockPubScreen(NULL))) return NULL;
        attr = *screen->Font;
    }
    o = NewObject(GETFONT_GetClass(), NULL,
        GA_ID, ID_FONT,
        GA_RelVerify, TRUE,
        GA_TabCycle, TRUE,
        GA_Disabled, font_choice(setting) != FONT_OWN,
        GETFONT_TextAttr, (ULONG)&attr,     /* copied */
        GETFONT_TitleText, (ULONG)S(MSG_ASL_FONT),
        GETFONT_MinHeight, FONT_MIN,
        GETFONT_MaxHeight, FONT_MAX,
        TAG_DONE);
    if (screen) UnlockPubScreen(NULL, screen);
    return o;
}

/**
 * @brief Make the gadget for choosing the theme.
 * @param setting The setting: a name or a path, see themepath.h.
 * @return The gadget or NULL.
 */
static Object *theme_field(const char *setting)
{
    static char path[THEMEPATH_SIZE];

    themepath_drawer(setting, path);
    strcat(path, setting);
    return NewObject(GETFILE_GetClass(), NULL,
        GA_ID, ID_THEME,
        GA_RelVerify, TRUE,
        GA_TabCycle, TRUE,
        GA_Disabled, !*setting,
        GETFILE_TitleText, (ULONG)S(MSG_ASL_THEME),
        GETFILE_FullFile, (ULONG)path,
        GETFILE_FullFileExpand, FALSE,      /* keep ENVARC: */
        GETFILE_RejectIcons, TRUE,
        GETFILE_ReadOnly, TRUE,
        TAG_DONE);
}

/**
 * @brief Make the contents of the window.
 * @param s The settings to show.
 * @return The root group or NULL.
 */
static Object *build(const Settings *s)
{
    Settings standard;
    static STRPTR contents[CONTENT_COUNT + 2], groupings[GROUP_COUNT + 2], quicks[QUICK_COUNT + 2],
                  positions[POSITION_COUNT + 1], fonts[4], themes[3];
    BOOL bar_as_theme = s->bar_width == SETTING_THEME, width_as_theme = s->button_width == SETTING_THEME;

    settings_defaults(&standard);
    settings_merge(&standard, &standard);
    /* one place later than in enum ButtonContent, enum GroupMode and enum QuickMode */
    contents[0] = (STRPTR)S(MSG_AS_THEME);
    contents[1 + CONTENT_BOTH] = (STRPTR)S(MSG_CONTENT_BOTH);
    contents[1 + CONTENT_ICONS] = (STRPTR)S(MSG_CONTENT_ICONS);
    contents[1 + CONTENT_TEXT] = (STRPTR)S(MSG_CONTENT_TEXT);
    groupings[0] = contents[0];
    groupings[1 + GROUP_NEVER] = (STRPTR)S(MSG_GROUPING_NEVER);
    groupings[1 + GROUP_FULL] = (STRPTR)S(MSG_GROUPING_FULL);
    groupings[1 + GROUP_ALWAYS] = (STRPTR)S(MSG_GROUPING_ALWAYS);
    quicks[0] = contents[0];
    quicks[1 + QUICK_OFF] = (STRPTR)S(MSG_QUICK_OFF);
    quicks[1 + QUICK_AREA] = (STRPTR)S(MSG_QUICK_AREA);
    quicks[1 + QUICK_MERGED] = (STRPTR)S(MSG_QUICK_MERGED);
    positions[POSITION_LEFT] = (STRPTR)S(MSG_POSITION_LEFT);
    positions[POSITION_CENTER] = (STRPTR)S(MSG_POSITION_CENTER);
    positions[POSITION_RIGHT] = (STRPTR)S(MSG_POSITION_RIGHT);
    fonts[FONT_AS_THEME] = (STRPTR)S(MSG_AS_THEME);
    fonts[FONT_SCREEN] = (STRPTR)S(MSG_FONT_SCREEN);
    fonts[FONT_OWN] = (STRPTR)S(MSG_FONT_OWN);
    themes[0] = (STRPTR)S(MSG_THEME_NONE);
    themes[1] = (STRPTR)S(MSG_THEME_FILE);
    on_top = checkbox(ID_ONTOP, MSG_ONTOP, s->on_top != 0);
    auto_hide = checkbox(ID_AUTOHIDE, MSG_AUTOHIDE, s->auto_hide != 0);
    interval = integer(ID_INTERVAL, s->interval, INTERVAL_MIN, INTERVAL_MAX, 50);
    /* where the theme decides, the standard value is shown */
    button_width = integer(ID_WIDTH, width_as_theme ? standard.button_width : s->button_width,
                           BUTTON_WIDTH_MIN, BUTTON_WIDTH_MAX, 1);
    if (button_width) SetAttrs(button_width, GA_Disabled, width_as_theme, TAG_DONE);
    width_kind = number_kind(ID_WIDTHKIND, !width_as_theme);
    content = chooser(ID_CONTENT, contents, s->button_content == SETTING_THEME ? 0 : 1 + s->button_content);
    grouping = chooser(ID_GROUPING, groupings, s->group == SETTING_THEME ? 0 : 1 + s->group);
    bar_width = integer(ID_BARWIDTH, s->bar_width > 0 ? s->bar_width : standard.bar_width,
                        BAR_WIDTH_MIN, BAR_WIDTH_MAX, 5);
    if (bar_width) SetAttrs(bar_width, GA_Disabled, s->bar_width <= 0, TAG_DONE);
    bar_kind = bar_choice(s->bar_width);
    bar_position = chooser(ID_POSITION, positions, bar_as_theme || s->bar_position == SETTING_THEME ?
                                                   standard.bar_position : s->bar_position);
    if (bar_position) SetAttrs(bar_position, GA_Disabled, bar_as_theme, TAG_DONE);
    font_kind = chooser(ID_FONTKIND, fonts, font_choice(s->font));
    font = font_field(s->font);
    theme_kind = chooser(ID_THEMEKIND, themes, *s->theme != 0);
    theme = theme_field(s->theme);
    hints = checkbox(ID_HINTS, MSG_HINTS, s->hints != 0);
    quick = chooser(ID_QUICK, quicks, s->quick == SETTING_THEME ? 0 : 1 + s->quick);
    symbols = checkbox(ID_SYMBOLS, MSG_SYMBOLS, s->symbols != 0);
    program_icons = checkbox(ID_PROGRAMS, MSG_PROGRAMICONS, s->program_icons != 0);
    attention = checkbox(ID_ATTENTION, MSG_ATTENTION, s->attention != 0);
    collect_applets(s->applets);
    make_nodes();
    applet_list = applet_field();
    up = button(ID_UP, MSG_UP);
    if (up) SetAttrs(up, GA_Disabled, TRUE, TAG_DONE);
    down = button(ID_DOWN, MSG_DOWN);
    if (down) SetAttrs(down, GA_Disabled, TRUE, TAG_DONE);
    options = button(ID_OPTIONS, MSG_TT_BUTTON);
    if (options) SetAttrs(options, GA_Disabled, TRUE, TAG_DONE);
    menu_icons = theme_switch(ID_MENUICONS, s->menu_icons);
    recent = checkbox(ID_RECENT, MSG_RECENT, s->recent != 0);
    recent_count = integer(ID_COUNT, s->recent_count, RECENT_COUNT_MIN, RECENT_COUNT_MAX, 1);
    if (recent_count) SetAttrs(recent_count, GA_Disabled, !s->recent, TAG_DONE);
    menu_key = key_field(ID_KEY, s->menu_key);
    window_key = key_field(ID_WINDOWKEY, s->window_key);
    switcher = checkbox(ID_SWITCHER, MSG_SWITCHER, s->switcher != 0);
    clock_on = checkbox(ID_CLOCK, MSG_CLOCK, s->clock != 0);
    clock_date = checkbox(ID_DATE, MSG_CLOCKDATE, s->clock_date != 0);
    if (clock_date) SetAttrs(clock_date, GA_Disabled, !s->clock, TAG_DONE);

    pages = NewObject(PAGE_GetClass(), NULL,
        /* what themes are about: the theme and all it may suggest */
        PAGE_Add, (ULONG)NewObject(LAYOUT_GetClass(), NULL, PAGE_GROUP,
            LABELLED_ROW(halves(theme_kind, theme), MSG_THEME),
            LABELLED_ROW(halves(font_kind, font), MSG_FONT),
            LABELLED_ROW(halves(bar_kind, bar_width), MSG_BARWIDTH),
            LABELLED_ROW(bar_position, MSG_POSITION),
            LABELLED_ROW(halves(width_kind, button_width), MSG_WIDTH),
            LABELLED_ROW(content, MSG_CONTENT),
            LABELLED_ROW(grouping, MSG_GROUPING),
            LABELLED_ROW(quick, MSG_QUICK),
            LABELLED_ROW(menu_icons, MSG_MENUICONS),
            LAYOUT_AddChild, (ULONG)filler(),
            TAG_DONE),
        PAGE_Add, (ULONG)NewObject(LAYOUT_GetClass(), NULL, PAGE_GROUP,
            ROW(on_top),
            ROW(auto_hide),
            ROW(hints),
            ROW(attention),
            ROW(program_icons),
            ROW(halves(clock_on, clock_date)),
            LABELLED_ROW(window_key, MSG_WINDOWKEY),
            ROW(switcher),
            LABELLED_ROW(halves(interval, filler()), MSG_INTERVAL),
            LAYOUT_AddChild, (ULONG)filler(),
            TAG_DONE),
        PAGE_Add, (ULONG)NewObject(LAYOUT_GetClass(), NULL, PAGE_GROUP,
            ROW(recent),
            LABELLED_ROW(halves(recent_count, filler()), MSG_RECENTCOUNT),
            LABELLED_ROW(menu_key, MSG_MENUKEY),
            LAYOUT_AddChild, (ULONG)filler(),
            TAG_DONE),
        PAGE_Add, (ULONG)NewObject(LAYOUT_GetClass(), NULL, PAGE_GROUP,
            ROW(symbols),
            LAYOUT_AddChild, (ULONG)applet_list,
            ROW(NewObject(LAYOUT_GetClass(), NULL,
                LAYOUT_Orientation, LAYOUT_ORIENT_HORIZ,
                LAYOUT_AddChild, (ULONG)up,
                CHILD_WeightedWidth, 0,
                LAYOUT_AddChild, (ULONG)down,
                CHILD_WeightedWidth, 0,
                LAYOUT_AddChild, (ULONG)options,
                CHILD_WeightedWidth, 0,
                LAYOUT_AddChild, (ULONG)filler(),
                TAG_DONE)),
            TAG_DONE),
        PAGE_Add, (ULONG)NewObject(LAYOUT_GetClass(), NULL, PAGE_GROUP,
            LAYOUT_AddChild, (ULONG)about_gadget(),
            TAG_DONE),
        TAG_DONE);
    if (!pages) return NULL;

    return NewObject(LAYOUT_GetClass(), NULL,
        LAYOUT_Orientation,   LAYOUT_ORIENT_VERT,
        LAYOUT_SpaceOuter,    TRUE,
        LAYOUT_LeftSpacing,   AREA_SPACING,
        LAYOUT_RightSpacing,  AREA_SPACING,
        LAYOUT_TopSpacing,    AREA_SPACING,
        LAYOUT_BottomSpacing, AREA_SPACING,
        LAYOUT_InnerSpacing,  AREA_SPACING,
        LAYOUT_DeferLayout,   TRUE,
        LAYOUT_AddChild, (ULONG)tab_gadget(),
        /* positive actions left, negative right, each as wide as its text */
        LAYOUT_AddChild, (ULONG)NewObject(LAYOUT_GetClass(), NULL,
            LAYOUT_Orientation, LAYOUT_ORIENT_HORIZ,
            LAYOUT_AddChild, (ULONG)button(ID_SAVE, MSG_SAVE),
            CHILD_WeightedWidth, 0,
            LAYOUT_AddChild, (ULONG)button(ID_USE, MSG_USE),
            CHILD_WeightedWidth, 0,
            LAYOUT_AddChild, (ULONG)filler(),
            LAYOUT_AddChild, (ULONG)button(ID_CANCEL, MSG_CANCEL),
            CHILD_WeightedWidth, 0,
            TAG_DONE),
        CHILD_WeightedHeight, 0,
        TAG_DONE);
}

/**
 * @brief Get an attribute of an object.
 * @param o The object.
 * @param attr The attribute.
 * @return Its value.
 */
static ULONG get(Object *o, ULONG attr)
{
    ULONG value = 0;

    GetAttr(attr, o, &value);
    return value;
}

/**
 * @brief Test the description of a key.
 * @param key The description.
 * @return FALSE if commodities.library does not understand it.
 */
static BOOL valid_key(const char *key)
{
    IX ix;

    while (*key == ' ') key++;
    if (!*key || !CxBase) return TRUE;
    memset(&ix, 0, sizeof ix);
    ix.ix_Version = IX_VERSION;
    return ParseIX((STRPTR)key, &ix) == 0;
}

/**
 * @brief Get the setting of a gadget from theme_switch().
 * @param o The gadget.
 * @return 1, 0 or #SETTING_THEME.
 */
static int get_switch(Object *o)
{
    LONG n = get(o, CHOOSER_Selected);

    return n ? n == 1 : SETTING_THEME;
}

/**
 * @brief Enable or disable a gadget of a page, which may be hidden.
 * @param o The gadget.
 * @param disabled Whether it cannot be used.
 */
static void disable(Object *o, BOOL disabled)
{
    /* some classes, like getfont.gadget, only report that they have to be redrawn */
    if (SetPageGadgetAttrs((struct Gadget *)o, pages, win, NULL, GA_Disabled, disabled, TAG_DONE))
        RefreshPageGadget((struct Gadget *)o, pages, win, NULL);
}

/** @brief Enable the buttons for what can be done with the selected applet. */
static void update_buttons(void)
{
    LONG i = get(applet_list, LISTBROWSER_Selected);

    if (i >= applets.count) i = -1;     /* the line that says that there are none */
    disable(up, i < 1);
    disable(down, i < 0 || i == applets.count - 1);
    disable(options, i < 0 || applets_find(&files, applets.applet[i].name) < 0);
}

/**
 * @brief Edit the tooltypes of the selected applet.
 *
 * They are saved at once, independent of the settings in this window.
 *
 * @param window The window object.
 */
static void edit_applet(Object *window)
{
    LONG i = get(applet_list, LISTBROWSER_Selected);
    static char path[256], reason[84];
    const char *name;
    LONG result, problem = ERROR_OBJECT_NOT_FOUND;

    if (i < 0 || i >= applets.count) return;
    name = applets.applet[i].name;
    if (applets_find(&files, name) < 0) return;
    if (!applet_file(name, path, sizeof path)) {
        result = TOOLWIN_NOREAD;
    } else {
        result = toolwin_edit(window, win, name, path, &problem);
    }
    reason[0] = 0;
    switch (result) {
    case TOOLWIN_SAVED: save_notify(); break;
    case TOOLWIN_NOWINDOW: error(MSG_ERR_WINDOW, ""); break;
    case TOOLWIN_LARGE: error(MSG_TT_ERR_LARGE, name); break;
    case TOOLWIN_NOREAD:
    case TOOLWIN_NOWRITE:
        Fault(problem, NULL, (STRPTR)reason, sizeof reason);
        error(result == TOOLWIN_NOREAD ? MSG_TT_ERR_READ : MSG_TT_ERR_WRITE, reason);
        break;
    }
}

/**
 * @brief Move the selected applet.
 * @param step -1 for up, 1 for down.
 */
static void move_applet(int step)
{
    LONG i = get(applet_list, LISTBROWSER_Selected);

    if (i < 0 || i >= applets.count) return;
    read_checks();
    /* the lines must not change while the gadget has them */
    SetPageGadgetAttrs((struct Gadget *)applet_list, pages, win, NULL, LISTBROWSER_Labels, ~0UL, TAG_DONE);
    i = applets_move(&applets, i, step);
    make_nodes();
    if (SetPageGadgetAttrs((struct Gadget *)applet_list, pages, win, NULL,
                           LISTBROWSER_Labels, (ULONG)&nodes,
                           LISTBROWSER_Selected, i,
                           LISTBROWSER_MakeVisible, i,
                           TAG_DONE))
        RefreshPageGadget((struct Gadget *)applet_list, pages, win, NULL);
    update_buttons();
}

/**
 * @brief Get the setting for the font.
 * @param[out] out The setting, room for #FONT_SIZE characters; "" also if the
 *                 name is too long.
 */
static void get_font(char *out)
{
    const struct TextAttr *attr = (const struct TextAttr *)get(font, GETFONT_TextAttr);
    int n;

    LONG kind = get(font_kind, CHOOSER_Selected);

    strcpy(out, kind == FONT_AS_THEME ? FONT_THEME : "");
    if (kind != FONT_OWN || !attr || !attr->ta_Name || !*attr->ta_Name ||
        strlen((const char *)attr->ta_Name) + 5 > FONT_SIZE)
        return;
    strcpy(out, (const char *)attr->ta_Name);
    out += strlen(out);
    n = attr->ta_YSize;
    *out++ = '/';
    if (n >= 100) *out++ = '0' + n / 100 % 10;
    if (n >= 10) *out++ = '0' + n / 10 % 10;
    *out++ = '0' + n % 10;
    *out = 0;
}

/**
 * @brief Get the setting for the theme.
 *
 * A theme that is found by its name is kept by it.
 *
 * @param[out] out The setting, room for #THEME_SIZE characters; "" for none,
 *                 also if only a drawer was chosen or the path is too long.
 */
static void get_theme(char *out)
{
    const char *path = (const char *)get(theme, GETFILE_FullFile);
    char drawer[THEMEPATH_SIZE];
    int len;

    *out = 0;
    if (!get(theme_kind, CHOOSER_Selected) || !path) return;
    themepath_drawer((const char *)FilePart((STRPTR)path), drawer);
    len = strlen(drawer);
    if (!Strnicmp((STRPTR)path, (STRPTR)drawer, len) && !strchr(path + len, '/')) path += len;
    len = strlen(path);
    if (len >= THEME_SIZE || !len || path[len - 1] == ':' || path[len - 1] == '/') return;
    strcpy(out, path);
}

/**
 * @brief Get the description of a key.
 * @param field Its gadget.
 * @param[out] key The description, room for #HOTKEY_SIZE characters.
 * @return FALSE if it is not valid (a requester was shown).
 */
static BOOL get_key(Object *field, char *key)
{
    strncpy(key, (const char *)get(field, STRINGA_TextVal), HOTKEY_SIZE - 1);
    key[HOTKEY_SIZE - 1] = 0;
    if (valid_key(key)) return TRUE;
    error(MSG_ERR_KEY, key);
    return FALSE;
}

/**
 * @brief Write what the gadgets show.
 * @param permanent Whether it is saved for good.
 * @return FALSE if that failed (a requester was shown).
 */
static BOOL store(BOOL permanent)
{
    static char reason[84];
    Settings s;
    LONG problem, n;

    settings_defaults(&s);
    s.on_top = get(on_top, CHECKBOX_Checked) != 0;
    s.auto_hide = get(auto_hide, CHECKBOX_Checked) != 0;
    s.interval = get(interval, INTEGER_Number);
    /* the settings that the theme decides have this as their default */
    if (get(width_kind, CHOOSER_Selected)) s.button_width = get(button_width, INTEGER_Number);
    if ((n = get(content, CHOOSER_Selected))) s.button_content = n - 1;
    if ((n = get(grouping, CHOOSER_Selected))) s.group = n - 1;
    if (get(bar_kind, CHOOSER_Selected)) {
        s.bar_width = get(bar_kind, CHOOSER_Selected) == BAR_AUTOMATIC ? BAR_WIDTH_AUTO :
                      get(bar_width, INTEGER_Number);
        s.bar_position = get(bar_position, CHOOSER_Selected);
    }
    if ((n = get(quick, CHOOSER_Selected))) s.quick = n - 1;
    s.symbols = get(symbols, CHECKBOX_Checked) != 0;
    s.program_icons = get(program_icons, CHECKBOX_Checked) != 0;
    s.attention = get(attention, CHECKBOX_Checked) != 0;
    s.switcher = get(switcher, CHECKBOX_Checked) != 0;
    s.hints = get(hints, CHECKBOX_Checked) != 0;
    s.menu_icons = get_switch(menu_icons);
    s.recent = get(recent, CHECKBOX_Checked) != 0;
    s.recent_count = get(recent_count, INTEGER_Number);
    s.clock = get(clock_on, CHECKBOX_Checked) != 0;
    s.clock_date = get(clock_date, CHECKBOX_Checked) != 0;
    read_checks();
    applets_write(&applets, s.applets);
    get_font(s.font);
    get_theme(s.theme);
    if (!get_key(menu_key, s.menu_key) || !get_key(window_key, s.window_key)) return FALSE;
    if (!(problem = save_settings(&s, permanent))) return TRUE;
    reason[0] = 0;
    Fault(problem, NULL, (STRPTR)reason, sizeof reason);
    error(MSG_ERR_WRITE, reason);
    return FALSE;
}

/**
 * @brief Handle the waiting events of the window.
 * @param window The window object.
 * @return FALSE if the program shall end.
 */
static BOOL handle(Object *window)
{
    ULONG result, n;
    UWORD code;

    while ((result = DoMethod(window, WM_HANDLEINPUT, (ULONG)&code)) != WMHI_LASTMSG) {
        switch (result & WMHI_CLASSMASK) {
        case WMHI_CLOSEWINDOW:
            return FALSE;
        case WMHI_VANILLAKEY:
            if ((result & WMHI_KEYMASK) == KEY_ESC) return FALSE;
            break;
        case WMHI_GADGETUP:
            switch (result & WMHI_GADGETMASK) {
            case ID_SAVE: if (store(TRUE)) return FALSE; break;
            case ID_USE: if (store(FALSE)) return FALSE; break;
            case ID_CANCEL: return FALSE;
            case ID_FONTKIND:
                disable(font, get(font_kind, CHOOSER_Selected) != FONT_OWN);
                break;
            case ID_BARKIND:
                disable(bar_width, get(bar_kind, CHOOSER_Selected) != BAR_OWN);
                disable(bar_position, !get(bar_kind, CHOOSER_Selected));
                break;
            case ID_WIDTHKIND:
                disable(button_width, !get(width_kind, CHOOSER_Selected));
                break;
            case ID_FONT:
                gfRequestFont(font, win);
                break;
            case ID_THEMEKIND:
                disable(theme, !get(theme_kind, CHOOSER_Selected));
                break;
            case ID_THEME:
                gfRequestFile(theme, win);
                break;
            case ID_APPLETS:
                n = get(applet_list, LISTBROWSER_RelEvent);
                update_buttons();
                if (n & LBRE_DOUBLECLICK) edit_applet(window);
                break;
            case ID_OPTIONS: edit_applet(window); break;
            case ID_UP: move_applet(-1); break;
            case ID_DOWN: move_applet(1); break;
            case ID_RECENT:
                disable(recent_count, !get(recent, CHECKBOX_Checked));
                break;
            case ID_CLOCK:
                disable(clock_date, !get(clock_on, CHECKBOX_Checked));
                break;
            }
            break;
        }
    }
    return TRUE;
}

/**
 * @brief Open the window and wait until it is closed.
 * @return FALSE if it could not be opened.
 */
static BOOL run(void)
{
    Settings s;
    Object *root, *window;
    ULONG got = 0, sig;

    settings_defaults(&s);
    prefsfile_read(&s);
    if (!(root = build(&s))) {
        free_tabs();
        free_nodes();
        return FALSE;
    }
    window = NewObject(WINDOW_GetClass(), NULL,
        WA_Title,           (ULONG)S(MSG_TITLE),
        WA_Activate,        TRUE,
        WA_DepthGadget,     TRUE,
        WA_DragBar,         TRUE,
        WA_CloseGadget,     TRUE,
        WA_SizeGadget,      TRUE,
        WA_IDCMP,           IDCMP_VANILLAKEY,
        WINDOW_Position,    WPOS_CENTERSCREEN,
        WINDOW_ParentGroup, (ULONG)root,
        TAG_DONE);
    if (!window) {
        DisposeObject(root);
        free_tabs();
        free_nodes();
        return FALSE;
    }
    if ((win = (struct Window *)DoMethod(window, WM_OPEN))) {
        sig = get(window, WINDOW_SigMask);
        do {
            got = Wait(sig | SIGBREAKF_CTRL_C | SIGBREAKF_CTRL_F);
            if (got & SIGBREAKF_CTRL_F) {
                WindowToFront(win);
                ActivateWindow(win);
            }
        } while (!(got & SIGBREAKF_CTRL_C) && handle(window));
        win = NULL;
        got = TRUE;
    }
    DisposeObject(window);
    free_tabs();
    free_nodes();
    return got != 0;
}

/**
 * @brief Program start, from the Shell or the Workbench.
 * @return A DOS return code.
 */
int main(void)
{
    int rc = RETURN_OK;

    if (!single_instance()) return RETURN_OK;
    locale_open();
    if (!open_classes()) {
        rc = RETURN_FAIL;
    } else {
        about_open(VERSION_TEXT);
        if (!run()) {
            error(MSG_ERR_WINDOW, "");
            rc = RETURN_FAIL;
        }
        about_close();
    }
    close_classes();
    locale_close();
    RemPort(&port);
    return rc;
}
