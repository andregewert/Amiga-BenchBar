/**
 * @file main.c
 * @brief BenchBarPrefs: window for the settings of BenchBar.
 *
 * A ReAction window. "Use" writes the settings file in ENV:, "Save" also the
 * one in ENVARC:. BenchBar watches the file, so both programs do not have to
 * know each other. There are too few settings for a list of categories. A
 * second start brings the open window to the front.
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
#include <gadgets/getfile.h>
#include <gadgets/getfont.h>
#include <gadgets/integer.h>
#include <gadgets/layout.h>
#include <gadgets/string.h>
#include <images/bevel.h>
#include <images/label.h>
#include <libraries/commodities.h>

#include <proto/button.h>
#include <proto/checkbox.h>
#include <proto/chooser.h>
#include <proto/commodities.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/getfile.h>
#include <proto/getfont.h>
#include <proto/integer.h>
#include <proto/intuition.h>
#include <proto/label.h>
#include <proto/layout.h>
#include <proto/string.h>
#include <proto/utility.h>
#include <proto/window.h>
#include <clib/alib_protos.h>

#include <string.h>

#include "locale.h"
#include "prefsfile.h"
#include "save.h"
#include "settings.h"
#include "themefile.h"

#define APPNAME      "BenchBarPrefs"        /**< name of the program */
#define VERSION_TEXT "0.1 (25.12.2026)"     /**< version for $VER */

#define FRAME_SIDE   8      /**< space left and right inside a frame */
#define FRAME_TOPBOT 6      /**< space above and below inside a frame */
#define ROW_SPACING  4      /**< space between the rows of a group */
#define AREA_SPACING 6      /**< space between window border, frames and buttons */
#define KEY_ESC      27     /**< character of Esc */

/** Stack of the program (the Workbench may give only 4 KB, too little for ReAction). */
unsigned long __stack = 32768;

struct IntuitionBase *IntuitionBase = NULL; /**< intuition.library */
struct Library *WindowBase = NULL;          /**< window.class */
struct Library *LayoutBase = NULL;          /**< layout.gadget */
struct Library *ButtonBase = NULL;          /**< button.gadget */
struct Library *CheckBoxBase = NULL;        /**< checkbox.gadget */
struct Library *ChooserBase = NULL;         /**< chooser.gadget */
struct Library *GetFileBase = NULL;         /**< getfile.gadget */
struct Library *GetFontBase = NULL;         /**< getfont.gadget */
struct Library *IntegerBase = NULL;         /**< integer.gadget */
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
    { &GetFileBase,  "gadgets/getfile.gadget", 44 },
    { &GetFontBase,  "gadgets/getfont.gadget", 44 },
    { &IntegerBase,  "gadgets/integer.gadget", 44 },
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
    ID_OWNFONT,     /**< own font */
    ID_FONT,        /**< choose the font */
    ID_USETHEME,    /**< with a theme */
    ID_THEME,       /**< choose the theme */
    ID_HINTS,       /**< hints */
    ID_QUICK,       /**< quick launch */
    ID_SYMBOLS,     /**< symbols of other programs */
    ID_ATTENTION,   /**< windows that need attention */
    ID_CONTENT,     /**< what the buttons show */
    ID_BARWIDTH,    /**< width of the bar */
    ID_POSITION,    /**< place of a narrower bar */
    ID_MENUICONS,   /**< icons in the menu */
    ID_RECENT,      /**< recent applications in the menu */
    ID_COUNT,       /**< their number */
    ID_KEY,         /**< key of the menu */
    ID_WINDOWKEY,   /**< key for the next window */
    ID_CLOCK,       /**< clock */
    ID_DATE,        /**< date in the clock */
    ID_SAVE,        /**< Save */
    ID_USE,         /**< Use */
    ID_CANCEL       /**< Cancel */
};

static struct MsgPort port;     /**< public port, finds a running program */
static BOOL port_added;         /**< whether the port is in the system list */
static struct Window *win;      /**< the window, while it is open */
static Object *on_top;          /**< checkbox: always in front */
static Object *auto_hide;       /**< checkbox: hide automatically */
static Object *interval;        /**< number: interval */
static Object *button_width;    /**< number: width of the buttons */
static Object *content;         /**< choice: what the buttons show */
static Object *bar_width;       /**< number: width of the bar in percent */
static Object *bar_position;    /**< choice: place of a narrower bar */
static Object *own_font;        /**< checkbox: own font */
static Object *font;            /**< the font, disabled without own font */
static Object *use_theme;       /**< checkbox: with a theme */
static Object *theme;           /**< file of the theme, disabled without one */
static Object *hints;           /**< checkbox: hints */
static Object *quick;           /**< checkbox: quick launch */
static Object *attention;       /**< checkbox: windows that need attention */
static Object *symbols;         /**< checkbox: symbols of other programs */
static Object *menu_icons;      /**< checkbox: icons in the menu */
static Object *recent;          /**< checkbox: recent applications in the menu */
static Object *recent_count;    /**< number: how many, disabled without them */
static Object *menu_key;        /**< text: key of the menu */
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

/** Tags of a vertical group with a frame and a title. */
#define FRAMED_GROUP(title) \
    LAYOUT_Orientation, LAYOUT_ORIENT_VERT, LAYOUT_BevelStyle, BVS_GROUP, \
    LAYOUT_Label, (ULONG)(title), LAYOUT_SpaceOuter, TRUE, \
    LAYOUT_LeftSpacing, FRAME_SIDE, LAYOUT_RightSpacing, FRAME_SIDE, \
    LAYOUT_TopSpacing, FRAME_TOPBOT, LAYOUT_BottomSpacing, FRAME_TOPBOT, \
    LAYOUT_InnerSpacing, ROW_SPACING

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
        GA_Disabled, !*setting,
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
 * @param setting The setting: a name in THEME_DRAWER or a path.
 * @return The gadget or NULL.
 */
static Object *theme_field(const char *setting)
{
    static char path[sizeof THEME_DRAWER + THEME_SIZE];

    path[0] = 0;
    if (!strchr(setting, ':') && !strchr(setting, '/')) strcpy(path, THEME_DRAWER);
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
    static STRPTR contents[CONTENT_COUNT + 1], positions[POSITION_COUNT + 1];

    contents[CONTENT_BOTH] = (STRPTR)S(MSG_CONTENT_BOTH);
    contents[CONTENT_ICONS] = (STRPTR)S(MSG_CONTENT_ICONS);
    contents[CONTENT_TEXT] = (STRPTR)S(MSG_CONTENT_TEXT);
    positions[POSITION_LEFT] = (STRPTR)S(MSG_POSITION_LEFT);
    positions[POSITION_CENTER] = (STRPTR)S(MSG_POSITION_CENTER);
    positions[POSITION_RIGHT] = (STRPTR)S(MSG_POSITION_RIGHT);
    on_top = checkbox(ID_ONTOP, MSG_ONTOP, s->on_top != 0);
    auto_hide = checkbox(ID_AUTOHIDE, MSG_AUTOHIDE, s->auto_hide != 0);
    interval = integer(ID_INTERVAL, s->interval, INTERVAL_MIN, INTERVAL_MAX, 50);
    button_width = integer(ID_WIDTH, s->button_width, BUTTON_WIDTH_MIN, BUTTON_WIDTH_MAX, 1);
    content = chooser(ID_CONTENT, contents, s->button_content);
    bar_width = integer(ID_BARWIDTH, s->bar_width, BAR_WIDTH_MIN, BAR_WIDTH_MAX, 5);
    bar_position = chooser(ID_POSITION, positions, s->bar_position);
    own_font = checkbox(ID_OWNFONT, MSG_OWNFONT, *s->font != 0);
    font = font_field(s->font);
    use_theme = checkbox(ID_USETHEME, MSG_THEME, *s->theme != 0);
    theme = theme_field(s->theme);
    hints = checkbox(ID_HINTS, MSG_HINTS, s->hints != 0);
    quick = checkbox(ID_QUICK, MSG_QUICK, s->quick != 0);
    symbols = checkbox(ID_SYMBOLS, MSG_SYMBOLS, s->symbols != 0);
    attention = checkbox(ID_ATTENTION, MSG_ATTENTION, s->attention != 0);
    menu_icons = checkbox(ID_MENUICONS, MSG_MENUICONS, s->menu_icons != 0);
    recent = checkbox(ID_RECENT, MSG_RECENT, s->recent != 0);
    recent_count = integer(ID_COUNT, s->recent_count, RECENT_COUNT_MIN, RECENT_COUNT_MAX, 1);
    if (recent_count) SetAttrs(recent_count, GA_Disabled, !s->recent, TAG_DONE);
    menu_key = key_field(ID_KEY, s->menu_key);
    window_key = key_field(ID_WINDOWKEY, s->window_key);
    clock_on = checkbox(ID_CLOCK, MSG_CLOCK, s->clock != 0);
    clock_date = checkbox(ID_DATE, MSG_CLOCKDATE, s->clock_date != 0);
    if (clock_date) SetAttrs(clock_date, GA_Disabled, !s->clock, TAG_DONE);

    return NewObject(LAYOUT_GetClass(), NULL,
        LAYOUT_Orientation,   LAYOUT_ORIENT_VERT,
        LAYOUT_SpaceOuter,    TRUE,
        LAYOUT_LeftSpacing,   AREA_SPACING,
        LAYOUT_RightSpacing,  AREA_SPACING,
        LAYOUT_TopSpacing,    AREA_SPACING,
        LAYOUT_BottomSpacing, AREA_SPACING,
        LAYOUT_InnerSpacing,  AREA_SPACING,
        LAYOUT_DeferLayout,   TRUE,
        LAYOUT_AddChild, (ULONG)NewObject(LAYOUT_GetClass(), NULL, FRAMED_GROUP(S(MSG_GROUP_BAR)),
            LAYOUT_AddChild, (ULONG)interval,
            CHILD_Label, (ULONG)label(MSG_INTERVAL),
            CHILD_WeightedHeight, 0,
            LAYOUT_AddChild, (ULONG)bar_width,
            CHILD_Label, (ULONG)label(MSG_BARWIDTH),
            CHILD_WeightedHeight, 0,
            LAYOUT_AddChild, (ULONG)bar_position,
            CHILD_Label, (ULONG)label(MSG_POSITION),
            CHILD_WeightedHeight, 0,
            LAYOUT_AddChild, (ULONG)content,
            CHILD_Label, (ULONG)label(MSG_CONTENT),
            CHILD_WeightedHeight, 0,
            LAYOUT_AddChild, (ULONG)button_width,
            CHILD_Label, (ULONG)label(MSG_WIDTH),
            CHILD_WeightedHeight, 0,
            LAYOUT_AddChild, (ULONG)window_key,
            CHILD_Label, (ULONG)label(MSG_WINDOWKEY),
            CHILD_WeightedHeight, 0,
            LAYOUT_AddChild, (ULONG)NewObject(LAYOUT_GetClass(), NULL,
                LAYOUT_Orientation, LAYOUT_ORIENT_HORIZ,
                LAYOUT_AddChild, (ULONG)own_font,
                CHILD_WeightedWidth, 0,
                LAYOUT_AddChild, (ULONG)font,
                TAG_DONE),
            CHILD_WeightedHeight, 0,
            LAYOUT_AddChild, (ULONG)NewObject(LAYOUT_GetClass(), NULL,
                LAYOUT_Orientation, LAYOUT_ORIENT_HORIZ,
                LAYOUT_AddChild, (ULONG)use_theme,
                CHILD_WeightedWidth, 0,
                LAYOUT_AddChild, (ULONG)theme,
                TAG_DONE),
            CHILD_WeightedHeight, 0,
            /* two columns, else the window is too high for small screens */
            LAYOUT_AddChild, (ULONG)NewObject(LAYOUT_GetClass(), NULL,
                LAYOUT_Orientation, LAYOUT_ORIENT_HORIZ,
                LAYOUT_AddChild, (ULONG)NewObject(LAYOUT_GetClass(), NULL,
                    LAYOUT_Orientation, LAYOUT_ORIENT_VERT,
                    LAYOUT_InnerSpacing, ROW_SPACING,
                    LAYOUT_AddChild, (ULONG)on_top,
                    CHILD_WeightedHeight, 0,
                    LAYOUT_AddChild, (ULONG)auto_hide,
                    CHILD_WeightedHeight, 0,
                    LAYOUT_AddChild, (ULONG)hints,
                    CHILD_WeightedHeight, 0,
                    TAG_DONE),
                LAYOUT_AddChild, (ULONG)NewObject(LAYOUT_GetClass(), NULL,
                    LAYOUT_Orientation, LAYOUT_ORIENT_VERT,
                    LAYOUT_InnerSpacing, ROW_SPACING,
                    LAYOUT_AddChild, (ULONG)quick,
                    CHILD_WeightedHeight, 0,
                    LAYOUT_AddChild, (ULONG)symbols,
                    CHILD_WeightedHeight, 0,
                    LAYOUT_AddChild, (ULONG)attention,
                    CHILD_WeightedHeight, 0,
                    TAG_DONE),
                TAG_DONE),
            CHILD_WeightedHeight, 0,
            TAG_DONE),
        CHILD_WeightedHeight, 0,
        LAYOUT_AddChild, (ULONG)NewObject(LAYOUT_GetClass(), NULL, FRAMED_GROUP(S(MSG_GROUP_MENU)),
            LAYOUT_AddChild, (ULONG)menu_key,
            CHILD_Label, (ULONG)label(MSG_MENUKEY),
            CHILD_WeightedHeight, 0,
            LAYOUT_AddChild, (ULONG)menu_icons,
            CHILD_WeightedHeight, 0,
            LAYOUT_AddChild, (ULONG)recent,
            CHILD_WeightedHeight, 0,
            LAYOUT_AddChild, (ULONG)recent_count,
            CHILD_Label, (ULONG)label(MSG_RECENTCOUNT),
            CHILD_WeightedHeight, 0,
            TAG_DONE),
        CHILD_WeightedHeight, 0,
        LAYOUT_AddChild, (ULONG)NewObject(LAYOUT_GetClass(), NULL, FRAMED_GROUP(S(MSG_GROUP_CLOCK)),
            LAYOUT_AddChild, (ULONG)clock_on,
            CHILD_WeightedHeight, 0,
            LAYOUT_AddChild, (ULONG)clock_date,
            CHILD_WeightedHeight, 0,
            TAG_DONE),
        CHILD_WeightedHeight, 0,
        LAYOUT_AddChild, (ULONG)filler(),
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
 * @brief Get the setting for the font.
 * @param[out] out The setting, room for #FONT_SIZE characters; "" if the font
 *                 of the screen is wanted or the name is too long.
 */
static void get_font(char *out)
{
    const struct TextAttr *attr = (const struct TextAttr *)get(font, GETFONT_TextAttr);
    int n;

    *out = 0;
    if (!get(own_font, CHECKBOX_Checked) || !attr || !attr->ta_Name || !*attr->ta_Name ||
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
 * Themes in the usual drawer are kept by their name.
 *
 * @param[out] out The setting, room for #THEME_SIZE characters; "" for none,
 *                 also if only a drawer was chosen or the path is too long.
 */
static void get_theme(char *out)
{
    const char *path = (const char *)get(theme, GETFILE_FullFile);
    int drawer = sizeof THEME_DRAWER - 1, len;

    *out = 0;
    if (!get(use_theme, CHECKBOX_Checked) || !path) return;
    if (!Strnicmp((STRPTR)path, (STRPTR)THEME_DRAWER, drawer) && !strchr(path + drawer, '/'))
        path += drawer;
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
    LONG problem;

    settings_defaults(&s);
    s.on_top = get(on_top, CHECKBOX_Checked) != 0;
    s.auto_hide = get(auto_hide, CHECKBOX_Checked) != 0;
    s.interval = get(interval, INTEGER_Number);
    s.button_width = get(button_width, INTEGER_Number);
    s.button_content = get(content, CHOOSER_Selected);
    s.bar_width = get(bar_width, INTEGER_Number);
    s.bar_position = get(bar_position, CHOOSER_Selected);
    s.quick = get(quick, CHECKBOX_Checked) != 0;
    s.symbols = get(symbols, CHECKBOX_Checked) != 0;
    s.attention = get(attention, CHECKBOX_Checked) != 0;
    s.hints = get(hints, CHECKBOX_Checked) != 0;
    s.menu_icons = get(menu_icons, CHECKBOX_Checked) != 0;
    s.recent = get(recent, CHECKBOX_Checked) != 0;
    s.recent_count = get(recent_count, INTEGER_Number);
    s.clock = get(clock_on, CHECKBOX_Checked) != 0;
    s.clock_date = get(clock_date, CHECKBOX_Checked) != 0;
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
    ULONG result;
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
            case ID_OWNFONT:
                /* unlike the others, getfont.gadget only reports that it has to be redrawn */
                if (SetGadgetAttrs((struct Gadget *)font, win, NULL,
                                   GA_Disabled, !get(own_font, CHECKBOX_Checked), TAG_DONE))
                    RefreshGList((struct Gadget *)font, win, NULL, 1);
                break;
            case ID_FONT:
                gfRequestFont(font, win);
                break;
            case ID_USETHEME:
                if (SetGadgetAttrs((struct Gadget *)theme, win, NULL,
                                   GA_Disabled, !get(use_theme, CHECKBOX_Checked), TAG_DONE))
                    RefreshGList((struct Gadget *)theme, win, NULL, 1);
                break;
            case ID_THEME:
                gfRequestFile(theme, win);
                break;
            case ID_RECENT:
                SetGadgetAttrs((struct Gadget *)recent_count, win, NULL,
                               GA_Disabled, !get(recent, CHECKBOX_Checked), TAG_DONE);
                break;
            case ID_CLOCK:
                SetGadgetAttrs((struct Gadget *)clock_date, win, NULL,
                               GA_Disabled, !get(clock_on, CHECKBOX_Checked), TAG_DONE);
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
    if (!(root = build(&s))) return FALSE;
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
    } else if (!run()) {
        error(MSG_ERR_WINDOW, "");
        rc = RETURN_FAIL;
    }
    close_classes();
    locale_close();
    RemPort(&port);
    return rc;
}
