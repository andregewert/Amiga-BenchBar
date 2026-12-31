/**
 * @file toolwin.c
 * @brief Window for the tooltypes of an applet.
 *
 * A list with checkboxes and below it a field for the text of the selected
 * line. The field reports its text only after Return or Tab, not when another
 * gadget is clicked, so take_over() fetches it before each operation.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <intuition/gadgetclass.h>
#include <classes/window.h>
#include <gadgets/button.h>
#include <gadgets/layout.h>
#include <gadgets/listbrowser.h>
#include <gadgets/string.h>
#include <images/label.h>
#include <workbench/workbench.h>

#include <proto/button.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/icon.h>
#include <proto/intuition.h>
#include <proto/label.h>
#include <proto/layout.h>
#include <proto/listbrowser.h>
#include <proto/string.h>
#include <proto/window.h>
#include <clib/alib_protos.h>

#include <string.h>

#include "locale.h"
#include "tooltypes.h"
#include "toolwin.h"

#define SPACING 6       /**< space around and between the parts */
#define KEY_ESC 27      /**< character of Esc */

/** The gadgets that can be operated. */
enum GadgetId {
    ID_TYPES = 1,   /**< the tooltypes */
    ID_TEXT,        /**< text of the selected one */
    ID_NEW,         /**< add one */
    ID_DELETE,      /**< delete the selected one */
    ID_SAVE,        /**< Save */
    ID_CANCEL       /**< Cancel */
};

static ToolTypes types;         /**< the lines */
static struct List nodes;       /**< those of the list; they point to the texts in #types */
static int current;             /**< line whose text is in the field, or -1 */
static struct Window *win;      /**< the window, while it is open */
static Object *list;            /**< the list */
static Object *field;           /**< text of the selected line, disabled without one */
static Object *remove_button;   /**< button: delete, disabled without a line */

/** @brief Free the lines of the list, which must not have them any more. */
static void free_nodes(void)
{
    if (nodes.lh_Head) FreeListBrowserList(&nodes);
    NewList(&nodes);
}

/** @brief Make the lines of the list. */
static void make_nodes(void)
{
    struct Node *n;
    int i;

    free_nodes();
    for (i = 0; i < types.count; i++) {
        n = AllocListBrowserNode(1,
            LBNA_CheckBox, TRUE,
            LBNA_Checked, types.line[i].on,
            LBNA_Column, 0, LBNCA_Text, (ULONG)types.line[i].text,
            TAG_DONE);
        if (n) AddTail(&nodes, n);
    }
}

/**
 * @brief Change a gadget and draw it if necessary.
 * @param o The gadget.
 * @param tag1 The attributes.
 */
static void set(Object *o, ULONG tag1, ...)
{
    if (SetGadgetAttrsA((struct Gadget *)o, win, NULL, (struct TagItem *)&tag1))
        RefreshGList((struct Gadget *)o, win, NULL, 1);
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
 * @brief Show the lines after a change.
 * @param selected The line to select, or -1.
 */
static void show_lines(int selected)
{
    /* the lines must not change while the gadget has them */
    set(list, LISTBROWSER_Labels, ~0UL, TAG_DONE);
    make_nodes();
    set(list, LISTBROWSER_Labels, (ULONG)&nodes, LISTBROWSER_Selected, selected,
        selected < 0 ? TAG_IGNORE : LISTBROWSER_MakeVisible, selected, TAG_DONE);
}

/** @brief Take over which lines are checked, which the gadget changes itself, and the text. */
static void take_over(void)
{
    struct Node *n;
    const char *text;
    int i = 0;

    for (n = nodes.lh_Head; n->ln_Succ && i < types.count; n = n->ln_Succ, i++) {
        ULONG on = 0;

        GetListBrowserNodeAttrs(n, LBNA_Checked, (ULONG)&on, TAG_DONE);
        types.line[i].on = on != 0;
    }
    if (current < 0 || !(text = (const char *)get(field, STRINGA_TextVal)) ||
        !strcmp(text, types.line[current].text)) return;
    i = get(list, LISTBROWSER_Selected);
    set(list, LISTBROWSER_Labels, ~0UL, TAG_DONE);
    tooltypes_set(&types.line[current], text);
    show_lines(i);
}

/**
 * @brief Show the text of the selected line in the field.
 * @param i The line, or -1.
 */
static void show_text(int i)
{
    current = i >= 0 && i < types.count ? i : -1;
    set(field, STRINGA_TextVal, (ULONG)(current < 0 ? "" : types.line[current].text),
        GA_Disabled, current < 0, TAG_DONE);
    set(remove_button, GA_Disabled, current < 0, TAG_DONE);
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
 * @brief Make a row of two buttons at the left and perhaps one at the right.
 * @param first The first one.
 * @param second The one beside it, or NULL.
 * @param last The one at the right, or NULL.
 * @return The group or NULL.
 */
static Object *button_row(Object *first, Object *second, Object *last)
{
    return NewObject(LAYOUT_GetClass(), NULL,
        LAYOUT_Orientation, LAYOUT_ORIENT_HORIZ,
        LAYOUT_AddChild, (ULONG)first,
        CHILD_WeightedWidth, 0,
        second ? LAYOUT_AddChild : TAG_IGNORE, (ULONG)second,
        second ? CHILD_WeightedWidth : TAG_IGNORE, 0,
        LAYOUT_AddChild, (ULONG)NewObject(LAYOUT_GetClass(), NULL, TAG_DONE),
        last ? LAYOUT_AddChild : TAG_IGNORE, (ULONG)last,
        last ? CHILD_WeightedWidth : TAG_IGNORE, 0,
        TAG_DONE);
}

/**
 * @brief Make the contents of the window.
 * @return The root group or NULL.
 */
static Object *build(void)
{
    static struct ColumnInfo columns[] = { { 100, NULL, 0 }, { -1, (STRPTR)~0, ~0UL } };

    make_nodes();
    list = NewObject(LISTBROWSER_GetClass(), NULL,
        GA_ID, ID_TYPES,
        GA_RelVerify, TRUE,
        GA_TabCycle, TRUE,
        LISTBROWSER_ColumnInfo, (ULONG)columns,
        LISTBROWSER_Labels, (ULONG)&nodes,
        LISTBROWSER_ShowSelected, TRUE,
        LISTBROWSER_Selected, -1,
        LISTBROWSER_MinVisible, 8,
        TAG_DONE);
    field = NewObject(STRING_GetClass(), NULL,
        GA_ID, ID_TEXT,
        GA_RelVerify, TRUE,
        GA_TabCycle, TRUE,
        GA_Disabled, TRUE,
        STRINGA_TextVal, (ULONG)"",
        STRINGA_MaxChars, TOOLTYPE_SIZE,
        STRINGA_MinVisible, 36,
        TAG_DONE);
    remove_button = button(ID_DELETE, MSG_TT_DELETE);
    if (remove_button) SetAttrs(remove_button, GA_Disabled, TRUE, TAG_DONE);
    return NewObject(LAYOUT_GetClass(), NULL,
        LAYOUT_Orientation,   LAYOUT_ORIENT_VERT,
        LAYOUT_SpaceOuter,    TRUE,
        LAYOUT_LeftSpacing,   SPACING,
        LAYOUT_RightSpacing,  SPACING,
        LAYOUT_TopSpacing,    SPACING,
        LAYOUT_BottomSpacing, SPACING,
        LAYOUT_InnerSpacing,  SPACING,
        LAYOUT_DeferLayout,   TRUE,
        LAYOUT_AddChild, (ULONG)list,
        LAYOUT_AddChild, (ULONG)field,
        CHILD_Label, (ULONG)NewObject(LABEL_GetClass(), NULL, LABEL_Text, (ULONG)S(MSG_TT_TEXT), TAG_DONE),
        CHILD_WeightedHeight, 0,
        LAYOUT_AddChild, (ULONG)button_row(button(ID_NEW, MSG_TT_NEW), remove_button, NULL),
        CHILD_WeightedHeight, 0,
        LAYOUT_AddChild, (ULONG)button_row(button(ID_SAVE, MSG_SAVE), NULL, button(ID_CANCEL, MSG_CANCEL)),
        CHILD_WeightedHeight, 0,
        TAG_DONE);
}

/**
 * @brief Handle the waiting events of the window.
 * @param window The window object.
 * @param root Its root group.
 * @return TRUE to save, FALSE to end without that, -1 to go on.
 */
static LONG handle(Object *window, Object *root)
{
    ULONG result;
    UWORD code;
    int i;

    while ((result = DoMethod(window, WM_HANDLEINPUT, (ULONG)&code)) != WMHI_LASTMSG) {
        switch (result & WMHI_CLASSMASK) {
        case WMHI_CLOSEWINDOW:
            return FALSE;
        case WMHI_VANILLAKEY:
            if ((result & WMHI_KEYMASK) == KEY_ESC) return FALSE;
            break;
        case WMHI_GADGETUP:
            if ((result & WMHI_GADGETMASK) == ID_CANCEL) return FALSE;
            take_over();
            switch (result & WMHI_GADGETMASK) {
            case ID_TYPES:
                i = get(list, LISTBROWSER_Selected);
                if (i != current) show_text(i);
                break;
            case ID_TEXT:
                /* without brackets that were typed */
                show_text(current);
                break;
            case ID_NEW:
                if ((i = tooltypes_add(&types)) < 0) {
                    DisplayBeep(win->WScreen);
                    break;
                }
                show_lines(i);
                show_text(i);
                ActivateLayoutGadget((struct Gadget *)root, win, NULL, (ULONG)field);
                break;
            case ID_DELETE:
                if (current < 0) break;
                set(list, LISTBROWSER_Labels, ~0UL, TAG_DONE);
                tooltypes_remove(&types, current);
                i = current < types.count ? current : types.count - 1;
                show_lines(i);
                show_text(i);
                break;
            case ID_SAVE:
                return TRUE;
            }
            break;
        }
    }
    return -1;
}

/**
 * @brief Open the window and wait until it is closed.
 * @param parent See toolwin_edit().
 * @param parent_win See toolwin_edit().
 * @param name See toolwin_edit().
 * @return TRUE to save, FALSE not to do so, -1 if it could not be opened.
 */
static LONG run(Object *parent, struct Window *parent_win, const char *name)
{
    static char title[120];
    Object *root, *window;
    LONG result = -1;
    UWORD code;

    current = -1;
    if (!(root = build())) return -1;
    strncpy(title, S(MSG_TT_TITLE), sizeof title - 40);
    strncat(title, name, 38);
    window = NewObject(WINDOW_GetClass(), NULL,
        WA_Title,           (ULONG)title,
        WA_Activate,        TRUE,
        WA_DepthGadget,     TRUE,
        WA_DragBar,         TRUE,
        WA_CloseGadget,     TRUE,
        WA_SizeGadget,      TRUE,
        WA_IDCMP,           IDCMP_VANILLAKEY,
        WINDOW_RefWindow,   (ULONG)parent_win,
        WINDOW_Position,    WPOS_CENTERWINDOW,
        WINDOW_ParentGroup, (ULONG)root,
        TAG_DONE);
    if (!window) {
        DisposeObject(root);
        return -1;
    }
    if ((win = (struct Window *)DoMethod(window, WM_OPEN))) {
        ULONG sig = get(window, WINDOW_SigMask), psig = get(parent, WINDOW_SigMask);

        do {
            ULONG got = Wait(sig | psig | SIGBREAKF_CTRL_C | SIGBREAKF_CTRL_F);

            if (got & SIGBREAKF_CTRL_C) {
                Signal(FindTask(NULL), SIGBREAKF_CTRL_C);   /* for the main window */
                result = FALSE;
                break;
            }
            if (got & SIGBREAKF_CTRL_F) {
                WindowToFront(win);
                ActivateWindow(win);
            }
            /* the busy main window only has to be redrawn */
            while (DoMethod(parent, WM_HANDLEINPUT, (ULONG)&code) != WMHI_LASTMSG) ;
            result = handle(window, root);
        } while (result < 0);
        win = NULL;
    }
    DisposeObject(window);
    return result;
}

/**
 * @brief Write the lines into the icon, if they have changed.
 * @param icon The icon; its other contents stay.
 * @param path The file of the applet.
 * @return enum ToolwinResult.
 */
static LONG store(struct DiskObject *icon, const char *path)
{
    char **old = (char **)icon->do_ToolTypes, **array;
    unsigned long pointers, size = tooltypes_room(&types, old, &pointers);
    LONG result = TOOLWIN_NONE, error;

    if (!(array = AllocVec(pointers * sizeof *array + size, MEMF_ANY))) {
        SetIoErr(ERROR_NO_FREE_STORE);
        return TOOLWIN_NOWRITE;
    }
    tooltypes_write(&types, old, array, (char *)(array + pointers));
    if (!tooltypes_same(old, array)) {
        /* the icon must get its own array back: FreeDiskObject() frees that */
        icon->do_ToolTypes = (APTR)array;
        result = PutDiskObject((STRPTR)path, icon) ? TOOLWIN_SAVED : TOOLWIN_NOWRITE;
        error = IoErr();
        icon->do_ToolTypes = (APTR)old;
        SetIoErr(error);
    }
    error = IoErr();
    FreeVec(array);
    SetIoErr(error);
    return result;
}

LONG toolwin_edit(Object *parent, struct Window *parent_win, const char *name, const char *path)
{
    struct DiskObject *icon;
    LONG result, error;

    if (!IconBase) {
        SetIoErr(ERROR_INVALID_RESIDENT_LIBRARY);
        return TOOLWIN_NOREAD;
    }
    if (!(icon = GetDiskObject((STRPTR)path))) {
        /* a damaged icon is not replaced */
        if (IoErr() != ERROR_OBJECT_NOT_FOUND) return TOOLWIN_NOREAD;
        if (!(icon = GetDefDiskObject(WBTOOL))) return TOOLWIN_NOREAD;
        icon->do_CurrentX = icon->do_CurrentY = NO_ICON_POSITION;
    }
    if (!tooltypes_read(&types, (char *const *)icon->do_ToolTypes)) {
        result = TOOLWIN_LARGE;
    } else {
        SetAttrs(parent, WA_BusyPointer, TRUE, TAG_DONE);
        result = run(parent, parent_win, name);
        SetAttrs(parent, WA_BusyPointer, FALSE, TAG_DONE);
        free_nodes();
        result = result < 0 ? TOOLWIN_NOWINDOW : result ? store(icon, path) : TOOLWIN_NONE;
    }
    error = IoErr();
    FreeDiskObject(icon);
    SetIoErr(error);
    return result;
}
