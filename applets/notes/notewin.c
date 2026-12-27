/**
 * @file notewin.c
 * @brief The window of Notes: a text editor with a scroller (ReAction).
 *
 * texteditor.gadget does not always report that it was scrolled with the
 * mouse or the keyboard, so sync_scroller() looks after each event. While the
 * gadget is active, these are the ticks of Intuition.
 *
 * The gadget knows the usual keys itself, except that for marking everything.
 * One it does not know makes it inactive and reaches the menu.
 *
 * Intuition only lets the user size a window with a sizing gadget, and that
 * needs a border as wide as itself. So the window without border has two
 * invisible gadgets (grips) of its own, over the frame of the editor. They are
 * at the edges that are not at the symbol; the other two stay there.
 */
#include <exec/types.h>
#include <devices/inputevent.h>
#include <dos/dos.h>
#include <intuition/icclass.h>
#include <intuition/intuition.h>
#include <intuition/gadgetclass.h>
#include <classes/window.h>
#include <gadgets/layout.h>
#include <gadgets/scroller.h>
#include <gadgets/texteditor.h>
#include <images/bevel.h>
#include <libraries/gadtools.h>

#include <clib/alib_protos.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/input.h>
#include <proto/intuition.h>
#include <proto/layout.h>
#include <proto/scroller.h>
#include <proto/texteditor.h>
#include <proto/window.h>

#include <string.h>

#include "locale.h"
#include "notefile.h"
#include "notewin.h"

struct IntuitionBase *IntuitionBase = NULL; /**< intuition.library */
struct Device *InputBase = NULL;             /**< input.device, only to ask for the mouse button */
struct Library *WindowBase = NULL;          /**< window.class */
struct Library *LayoutBase = NULL;          /**< layout.gadget */
struct Library *ScrollerBase = NULL;        /**< scroller.gadget */
struct Library *TextFieldBase = NULL;       /**< texteditor.gadget, called so in its header */

/** What is opened besides intuition.library. */
static const struct {
    struct Library **base;  /**< where its base is */
    const char *name;       /**< its name */
    ULONG version;          /**< lowest version */
} classes[] = {
    { &WindowBase,    "window.class", 44 },
    { &LayoutBase,    "gadgets/layout.gadget", 44 },
    { &ScrollerBase,  "gadgets/scroller.gadget", 44 },
    { &TextFieldBase, "gadgets/texteditor.gadget", 45 }
};
#define CLASS_COUNT ((int)(sizeof classes / sizeof *classes))   /**< their number */

#define COLUMNS 40      /**< width of the window in characters, the first time */
#define LINES   14      /**< its height in lines */

#define GRIP    5       /**< width of a grip */
#define CORNER  16      /**< so near to the end of a grip it moves both edges */

#define GRIP_LEFT 1     /**< a grip moves the left edge */
#define GRIP_ROW  2     /**< a grip moves the upper edge, or the lower one if the bar is above */

/** The grips; open_window() places the second one. */
static struct Gadget grips[2] = {
    { &grips[1], 0, 0, GRIP, 0, GFLG_GADGHNONE | GFLG_RELHEIGHT, GACT_IMMEDIATE, GTYP_BOOLGADGET,
      NULL, NULL, NULL, 0, NULL, 0, NULL },
    { NULL, 0, 0, 0, GRIP, GFLG_GADGHNONE | GFLG_RELWIDTH, GACT_IMMEDIATE, GTYP_BOOLGADGET,
      NULL, NULL, NULL, 0, NULL, 0, NULL }
};
static BOOL gripped;            /**< the grips are in the window */
static UWORD sizing;            /**< GRIP_... while the user holds one */
static NotesBox wanted;         /**< place of the window then */
static NotesBox area;           /**< where the window may be, from notes_area() */

/** Items of the menu, in the order of their texts from MSG_UNDO on. */
enum Item { ITEM_UNDO = 1, ITEM_REDO, ITEM_CUT, ITEM_COPY, ITEM_PASTE, ITEM_ALL };

/** The menu; make_menu() adds the texts. */
static struct NewMenu menu[] = {
    { NM_TITLE, NULL, NULL, 0, 0, NULL },
    { NM_ITEM, NULL, (STRPTR)"Z", 0, 0, (APTR)ITEM_UNDO },
    { NM_ITEM, NULL, (STRPTR)"Y", 0, 0, (APTR)ITEM_REDO },
    { NM_ITEM, NM_BARLABEL, NULL, 0, 0, NULL },
    { NM_ITEM, NULL, (STRPTR)"X", 0, 0, (APTR)ITEM_CUT },
    { NM_ITEM, NULL, (STRPTR)"C", 0, 0, (APTR)ITEM_COPY },
    { NM_ITEM, NULL, (STRPTR)"V", 0, 0, (APTR)ITEM_PASTE },
    { NM_ITEM, NM_BARLABEL, NULL, 0, 0, NULL },
    { NM_ITEM, NULL, (STRPTR)"A", 0, 0, (APTR)ITEM_ALL },
    { NM_END, NULL, NULL, 0, 0, NULL }
};

/** What the scroller tells the editor. */
static const struct TagItem to_editor[] = { { SCROLLER_Top, GA_TEXTEDITOR_Prop_First }, { TAG_DONE, 0 } };

static Object *window;          /**< the window object or NULL */
static struct Window *win;      /**< its window */
static Object *root;            /**< its group */
static Object *editor;          /**< the editor */
static Object *scroller;        /**< the scroller beside it */
static char *saved;             /**< the text as it is in the file, NULL for none */
static NotesBox place;          /**< place of the window as it is in the file */
static ULONG cursor_x;          /**< column of the cursor when the window was closed */
static ULONG cursor_y;          /**< its line */

/**
 * @brief Show a requester.
 * @param text Number of the text, with one %s.
 * @param gadgets Number of the text of the buttons.
 * @param name The string.
 * @return The answer as from EasyRequest().
 */
static LONG ask(LONG text, LONG gadgets, const char *name)
{
    struct EasyStruct es = { sizeof es, 0, NULL, NULL, NULL };

    es.es_Title = (STRPTR)S(MSG_TITLE);
    es.es_TextFormat = (STRPTR)S(text);
    es.es_GadgetFormat = (STRPTR)S(gadgets);
    return EasyRequestArgs(win, &es, NULL, (APTR)&name);
}

/**
 * @brief Show a requester about a DOS error.
 * @param text Number of the text, with one %s for the reason.
 * @param gadgets Number of the text of the buttons.
 * @param error The error code.
 * @return The answer as from EasyRequest().
 */
static LONG ask_error(LONG text, LONG gadgets, LONG error)
{
    char reason[84];

    reason[0] = 0;
    Fault(error, NULL, (STRPTR)reason, sizeof reason);
    return ask(text, gadgets, reason);
}

/** @brief Close the classes and intuition.library. */
static void close_classes(void)
{
    int i;

    for (i = 0; i < CLASS_COUNT; i++) {
        if (*classes[i].base) CloseLibrary(*classes[i].base);
        *classes[i].base = NULL;
    }
    if (IntuitionBase) CloseLibrary((struct Library *)IntuitionBase);
    IntuitionBase = NULL;
}

/**
 * @brief Open intuition.library and the classes.
 * @return FALSE if one is missing (the user was told).
 */
static BOOL open_classes(void)
{
    int i;

    if (!(IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 39)))
        return FALSE;
    /* a device in the ROM that is always there; only a function is called */
    Forbid();
    InputBase = (struct Device *)FindName(&SysBase->DeviceList, (STRPTR)"input.device");
    Permit();
    for (i = 0; i < CLASS_COUNT; i++) {
        if ((*classes[i].base = OpenLibrary((STRPTR)classes[i].name, classes[i].version))) continue;
        ask(MSG_ERR_OPEN, MSG_REQ_OK, classes[i].name);
        return FALSE;
    }
    return TRUE;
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

/** @brief Make the scroller show what the editor shows. */
static void sync_scroller(void)
{
    ULONG first = get(editor, GA_TEXTEDITOR_Prop_First);
    ULONG lines = get(editor, GA_TEXTEDITOR_Prop_Entries);
    ULONG visible = get(editor, GA_TEXTEDITOR_Prop_Visible);

    if (first == get(scroller, SCROLLER_Top) && lines == get(scroller, SCROLLER_Total) &&
        visible == get(scroller, SCROLLER_Visible)) return;
    SetGadgetAttrs((struct Gadget *)scroller, win, NULL,
        SCROLLER_Total, lines,
        SCROLLER_Visible, visible,
        SCROLLER_Top, first,
        TAG_DONE);
}

/** @brief Make the editor take the keys. */
static void focus(void)
{
    ActivateLayoutGadget((struct Gadget *)root, win, NULL, (ULONG)editor);
}

/** @brief Add the texts to the menu. */
static void make_menu(void)
{
    struct NewMenu *m;

    menu[0].nm_Label = (STRPTR)S(MSG_MENU);
    for (m = menu + 1; m->nm_Type != NM_END; m++) {
        if (m->nm_UserData) m->nm_Label = (STRPTR)S(MSG_UNDO + (LONG)m->nm_UserData - ITEM_UNDO);
    }
}

/**
 * @brief The place of the window.
 * @param[out] box The place.
 */
static void window_box(NotesBox *box)
{
    box->left = win->LeftEdge;
    box->top = win->TopEdge;
    box->width = win->Width;
    box->height = win->Height;
}

/**
 * @brief Notice that a grip is pressed; window.class does not report that.
 * @param h The hook.
 * @param object The window object.
 * @param msg The message of Intuition.
 * @return Not used.
 */
static ULONG grip_pressed(register struct Hook *h __asm("a0"), register Object *object __asm("a2"),
                          register struct IntuiMessage *msg __asm("a1"))
{
    int x = msg->MouseX, y = msg->MouseY;

    if (!gripped || msg->Class != IDCMP_GADGETDOWN) return 0;
    if (msg->IAddress == (APTR)&grips[0]) {
        sizing = GRIP_LEFT;
        if (grips[1].TopEdge < 0 ? y >= win->Height - CORNER : y < CORNER) sizing |= GRIP_ROW;
    } else if (msg->IAddress == (APTR)&grips[1]) {
        sizing = GRIP_ROW;
        if (x < CORNER) sizing |= GRIP_LEFT;
    } else {
        return 0;
    }
    window_box(&wanted);
    return 0;
}

static struct Hook grip_hook = { { NULL, NULL }, (ULONG (*)())grip_pressed, NULL, NULL };   /**< calls grip_pressed() */

/** @brief Let the held edges follow the mouse, until its button is released. */
static void size_window(void)
{
    const struct Screen *screen = win->WScreen;
    NotesBox box = wanted;

    if (!(PeekQualifier() & IEQUALIFIER_LEFTBUTTON)) {
        sizing = 0;
        focus();
        return;
    }
    notes_size(&box, &area, sizing & GRIP_LEFT ? screen->MouseX : -1, sizing & GRIP_ROW ? screen->MouseY : -1);
    if (!memcmp(&box, &wanted, sizeof box)) return;
    wanted = box;
    ChangeWindowBox(win, box.left, box.top, box.width, box.height);
}

/** @brief Mark the whole text. */
static void mark_all(void)
{
    char *text = (char *)DoGadgetMethod((struct Gadget *)editor, win, NULL, GM_TEXTEDITOR_ExportText, 0);
    ULONG last;

    if (!text) return;
    /* one too far if the editor has added a line end; it limits the number */
    SetGadgetAttrs((struct Gadget *)editor, win, NULL,
        GA_TEXTEDITOR_CursorY, notes_line_ends(text),
        TAG_DONE);
    last = get(editor, GA_TEXTEDITOR_CursorY);
    DoGadgetMethod((struct Gadget *)editor, win, NULL, GM_TEXTEDITOR_MarkText, 0, 0, 0,
                   notes_line_length(text, last), last);
    FreeVec(text);
}

/**
 * @brief Carry out an item of the menu.
 * @param code Its number from Intuition.
 */
static void menu_command(UWORD code)
{
    static const char *const commands[] = { "UNDO", "REDO", "CUT", "COPY", "PASTE" };
    const struct MenuItem *item = win->MenuStrip ? ItemAddress(win->MenuStrip, code) : NULL;
    ULONG id = item ? (ULONG)GTMENUITEM_USERDATA(item) : 0;

    if (id == ITEM_ALL) mark_all();
    else if (id) DoGadgetMethod((struct Gadget *)editor, win, NULL, GM_TEXTEDITOR_ARexxCmd, 0,
                                (ULONG)commands[id - ITEM_UNDO]);
    focus();
}

/**
 * @brief Make the gadgets of the window.
 * @param borderless Whether they need a border of their own.
 * @return FALSE on failure.
 */
static BOOL make_gadgets(BOOL borderless)
{
    editor = NewObject(TEXTEDITOR_GetClass(), NULL,
        GA_ID, 1,
        GA_RelVerify, TRUE,
        GA_TEXTEDITOR_HorizontalScroll, FALSE,      /* long lines are wrapped in the window */
        GA_TEXTEDITOR_Contents, (ULONG)(saved ? saved : ""),
        TAG_DONE);
    scroller = NewObject(SCROLLER_GetClass(), NULL,
        GA_ID, 2,
        GA_RelVerify, TRUE,
        SCROLLER_Orientation, SORIENT_VERT,
        SCROLLER_Arrows, TRUE,
        SCROLLER_ArrowDelta, 1,
        ICA_TARGET, (ULONG)editor,
        ICA_MAP, (ULONG)to_editor,
        TAG_DONE);
    if (!editor || !scroller) {
        if (scroller) DisposeObject(scroller);
        if (editor) DisposeObject(editor);
        return FALSE;
    }
    root = NewObject(LAYOUT_GetClass(), NULL,
        LAYOUT_Orientation, LAYOUT_ORIENT_HORIZ,
        LAYOUT_InnerSpacing, 0,
        LAYOUT_DeferLayout, TRUE,
        borderless ? LAYOUT_BevelStyle : TAG_IGNORE, BVS_THIN,
        LAYOUT_AddChild, (ULONG)editor,
        LAYOUT_AddChild, (ULONG)scroller,
        CHILD_WeightedWidth, 0,
        TAG_DONE);
    if (root) return TRUE;
    DisposeObject(scroller);
    DisposeObject(editor);
    return FALSE;
}

/**
 * @brief Open the window with its gadgets.
 * @param symbol See notewin_open().
 * @param borderless See notewin_open().
 * @return FALSE on failure; nothing is left then.
 */
static BOOL open_window(const NotesBox *symbol, BOOL borderless)
{
    struct Screen *screen = LockPubScreen((STRPTR)"Workbench");
    NotesBox box, opened;
    BOOL attach;

    if (!screen) return FALSE;
    notes_area(symbol, screen->Width, screen->Height, &area);
    attach = !notefile_read_box(&place);
    box = place;
    if (attach) {
        box.width = COLUMNS * screen->RastPort.TxWidth;
        box.height = LINES * screen->RastPort.TxHeight;
    }
    if (borderless) attach = TRUE;
    if (attach) notes_attach(&box, symbol, &area);
    else notes_fit(&box, &area);
    make_menu();
    if (make_gadgets(borderless)) {
        window = NewObject(WINDOW_GetClass(), NULL,
            borderless ? TAG_IGNORE : WA_Title, (ULONG)S(MSG_TITLE),
            WA_PubScreen, (ULONG)screen,
            WA_Left, box.left,
            WA_Top, box.top,
            WA_Width, box.width,
            WA_Height, box.height,
            WA_Activate, TRUE,
            WA_Borderless, borderless,
            WA_DepthGadget, !borderless,
            WA_DragBar, !borderless,
            WA_CloseGadget, !borderless,
            WA_SizeGadget, !borderless,
            /* the editor scrolls the contents, which leaves errors with simple refresh */
            WA_SmartRefresh, TRUE,
            WA_IDCMP, IDCMP_INTUITICKS | IDCMP_ACTIVEWINDOW | IDCMP_INACTIVEWINDOW | IDCMP_GADGETDOWN,
            WINDOW_IDCMPHook, (ULONG)&grip_hook,
            WINDOW_IDCMPHookBits, IDCMP_GADGETDOWN,
            WA_NewLookMenus, TRUE,
            WINDOW_NewMenu, (ULONG)menu,
            WINDOW_ParentGroup, (ULONG)root,
            TAG_DONE);
        if (!window) DisposeObject(root);
        else win = (struct Window *)DoMethod(window, WM_OPEN);
        if (window && !win) {
            DisposeObject(window);
            window = NULL;
        }
    }
    UnlockPubScreen(NULL, screen);
    if (!win) return FALSE;
    /* window.class may add the borders to the size, or need more for the gadgets */
    if (box.width < win->MinWidth) box.width = win->MinWidth;
    if (box.height < win->MinHeight) box.height = win->MinHeight;
    if (attach) notes_attach(&box, symbol, &area);
    else notes_fit(&box, &area);
    window_box(&opened);
    if (memcmp(&box, &opened, sizeof box)) ChangeWindowBox(win, box.left, box.top, box.width, box.height);
    if (borderless && InputBase) {
        grips[1].TopEdge = area.top ? 1 - GRIP : 0;
        grips[1].Flags = GFLG_GADGHNONE | GFLG_RELWIDTH | (area.top ? GFLG_RELBOTTOM : 0);
        /* before the layout, so that they get the click */
        AddGList(win, grips, 0, 2, NULL);
        gripped = TRUE;
    }
    return TRUE;
}

/**
 * @brief Save the text if it has changed.
 * @return 0 or the DOS error code.
 */
static LONG save(void)
{
    char *text;
    LONG length, error;

    if (!get(editor, GA_TEXTEDITOR_HasChanged)) return 0;
    text = (char *)DoGadgetMethod((struct Gadget *)editor, win, NULL, GM_TEXTEDITOR_ExportText, 0);
    if (!text) return ERROR_NO_FREE_STORE;
    length = notes_length(text);
    if ((error = notefile_write(text, length))) {
        FreeVec(text);
        return error;
    }
    text[length] = 0;
    FreeVec(saved);
    saved = text;
    SetGadgetAttrs((struct Gadget *)editor, win, NULL, GA_TEXTEDITOR_HasChanged, FALSE, TAG_DONE);
    return 0;
}

void notewin_load(void)
{
    notewin_free();
    notefile_read(&saved);
}

void notewin_free(void)
{
    FreeVec(saved);
    saved = NULL;
}

const char *notewin_text(void)
{
    return saved;
}

void notewin_open(const NotesBox *symbol, BOOL borderless)
{
    LONG error;
    char *text;

    if (open_classes()) {
        /* the user may have changed the file with another program */
        if ((error = notefile_read(&text))) {
            /* do not start with an empty text, it would replace this one */
            ask_error(MSG_ERR_READ, MSG_REQ_OK, error);
        } else {
            FreeVec(saved);
            saved = text;
            if (saved) saved[notes_length(saved)] = 0;
            if (open_window(symbol, borderless)) {
                SetGadgetAttrs((struct Gadget *)editor, win, NULL,
                    GA_TEXTEDITOR_LineEndingExport, LINEENDING_LF,
                    GA_TEXTEDITOR_CursorY, cursor_y,
                    GA_TEXTEDITOR_CursorX, cursor_x,
                    GA_TEXTEDITOR_HasChanged, FALSE,
                    TAG_DONE);
                sync_scroller();
                focus();
                return;
            }
            ask(MSG_ERR_WINDOW, MSG_REQ_OK, NULL);
        }
    }
    close_classes();
}

void notewin_close(BOOL end)
{
    NotesBox box;
    LONG error;

    if (!window) return;
    while ((error = save())) {
        LONG answer = ask_error(MSG_ERR_SAVE, end ? MSG_REQ_END : MSG_REQ_CLOSE, error);

        if (!answer) break;
        if (answer == 2) return;
    }
    cursor_x = get(editor, GA_TEXTEDITOR_CursorX);
    cursor_y = get(editor, GA_TEXTEDITOR_CursorY);
    window_box(&box);
    if (memcmp(&box, &place, sizeof box)) notefile_write_box(&box);
    if (gripped) RemoveGList(win, grips, 2);
    gripped = FALSE;
    sizing = 0;
    DisposeObject(window);
    window = NULL;
    win = NULL;
    close_classes();
}

BOOL notewin_is_open(void)
{
    return window != NULL;
}

ULONG notewin_signal(void)
{
    return window ? get(window, WINDOW_SigMask) : 0;
}

BOOL notewin_handle(void)
{
    BOOL close = FALSE, inactive = FALSE;
    ULONG result;
    UWORD code;

    if (!window) return FALSE;
    while ((result = DoMethod(window, WM_HANDLEINPUT, (ULONG)&code)) != WMHI_LASTMSG) {
        switch (result & WMHI_CLASSMASK) {
        case WMHI_CLOSEWINDOW: close = TRUE; break;
        case WMHI_ACTIVE: focus(); break;
        case WMHI_MENUPICK: menu_command(result & WMHI_MENUMASK); break;
        case WMHI_INACTIVE: inactive = TRUE; break;
        }
    }
    if (close) {
        notewin_close(FALSE);
        return TRUE;
    }
    if (sizing) size_window();
    sync_scroller();
    /* no complaint now: that comes when the window is closed */
    if (inactive) save();
    return inactive;
}
