/**
 * @file main.c
 * @brief AppDbEditor: window with the entries of the applications drawer.
 *
 * They are shown as a tree with the category that decides about the submenu
 * of the start menu, which is only one for each.
 *
 * Adds, changes and deletes desktop files. AppDb watches the drawer, so both
 * programs do not have to know each other. The applications drawer is the
 * current directory while the program runs. Icons that are dropped on the
 * window become new entries, one dialog after the other. A second start brings the open
 * window to the front. The argument ENTRY opens the dialog for an entry, also in
 * a program that is running already: it is sent there as a message.
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/ports.h>
#include <dos/dos.h>
#include <intuition/intuition.h>
#include <intuition/gadgetclass.h>
#include <classes/window.h>
#include <gadgets/layout.h>
#include <gadgets/listbrowser.h>

#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/layout.h>
#include <proto/listbrowser.h>
#include <proto/window.h>
#include <clib/alib_protos.h>

#include <string.h>

#include "deskfile.h"
#include "desktop.h"
#include "drops.h"
#include "editwin.h"
#include "entries.h"
#include "locale.h"
#include "ui.h"

#define VERSION_TEXT "0.1 (25.12.2026)"     /**< version for $VER */
#define DRAWER       "SYS:S/Applications"   /**< the applications drawer, as in AppDb */
#define MAX_LANGS    10                     /**< most languages of the user */
#define FILE_SIZE    108                    /**< longest file name, with NUL */

/** Stack of the program (the Workbench may give only 4 KB, too little for ReAction). */
unsigned long __stack = 32768;

/** Version string for the Version command. */
static const char verstag[] __attribute__((used)) = "$VER: " APPNAME " " VERSION_TEXT;

/** The gadgets that can be operated. */
enum GadgetId {
    ID_LIST = 1,    /**< the entries */
    ID_ADD,         /**< Add */
    ID_EDIT,        /**< Edit */
    ID_DELETE,      /**< Delete */
    ID_CLOSE        /**< Close */
};

/** The columns of the list. */
enum Column {
    COL_NAME,       /**< name of the category or entry */
    COL_COMMAND,    /**< command */
    COL_NOTE,       /**< why it is not in the menu */
    COL_COUNT       /**< number of columns */
};

/** Asks for the dialog of an entry; the receiver frees it, there is no reply. */
struct EntryMessage {
    struct Message msg;     /**< for exec */
    char file[FILE_SIZE];   /**< name of the desktop file */
};

static struct MsgPort port;             /**< public port, finds a running program, gets EntryMessage */
static ULONG port_signal;               /**< its signal mask, 0 if there is none */
static BOOL port_added;                 /**< whether the port is in the system list */
static const char *langs[MAX_LANGS];    /**< the user's languages */
static int nlangs;                      /**< their number */
static Entry *entries;                  /**< the desktop files */
static struct List nodes;               /**< the lines of the tree */

/** The categories, by enum MainCategory. */
static struct {
    struct Node *node;                  /**< its line, NULL if it has no entries */
    BOOL open;                          /**< whether its entries are shown */
} categories[MAIN_COUNT];

static struct ColumnInfo columns[COL_COUNT + 1];    /**< changed by the gadget */
static Object *window;                  /**< the window object */
static struct Window *win;              /**< the window, while it is open */
static Object *list;                    /**< the list */
static Object *edit;                    /**< button Edit */
static Object *del;                     /**< button Delete */

/**
 * @brief Register the public port, or ask a running program to show itself.
 * @param entry Name of an entry to be opened, or NULL.
 * @return TRUE if this is the only one.
 */
static BOOL single_instance(const char *entry)
{
    struct MsgPort *other;
    struct EntryMessage *m = NULL;
    BYTE bit = AllocSignal(-1);

    if (entry && strlen(entry) + sizeof ".desktop" <= FILE_SIZE &&
        (m = AllocVec(sizeof *m, MEMF_PUBLIC | MEMF_CLEAR))) {
        m->msg.mn_Length = sizeof *m;
        strcpy(m->file, entry);
        strcat(m->file, ".desktop");
    }

    port.mp_Node.ln_Type = NT_MSGPORT;
    port.mp_Node.ln_Name = (char *)APPNAME;
    port.mp_Flags = bit != -1 ? PA_SIGNAL : PA_IGNORE;
    port.mp_SigBit = bit;
    port.mp_SigTask = FindTask(NULL);
    Forbid();
    if ((other = FindPort((STRPTR)APPNAME))) {
        if (m) PutMsg(other, &m->msg);
        Signal(other->mp_SigTask, SIGBREAKF_CTRL_F);
    } else {
        AddPort(&port);     /* this also prepares the list of messages */
        port_added = TRUE;
        if (m) PutMsg(&port, &m->msg);
    }
    Permit();
    if (port_added && bit != -1) port_signal = 1UL << bit;
    else if (bit != -1) FreeSignal(bit);
    return port_added;
}

/**
 * @brief Lock the applications drawer, make it if necessary.
 * @param drawer Its path.
 * @return The lock or 0, then IoErr() tells the reason.
 */
static BPTR lock_drawer(const char *drawer)
{
    BPTR lock = Lock((STRPTR)drawer, ACCESS_READ);

    if (!lock && IoErr() == ERROR_OBJECT_NOT_FOUND && (lock = CreateDir((STRPTR)drawer))) {
        /* the lock of CreateDir() is exclusive, AppDb could not read the drawer */
        UnLock(lock);
        lock = Lock((STRPTR)drawer, ACCESS_READ);
    }
    return lock;
}

/**
 * @brief The category that is selected in the list.
 * @return An enum MainCategory, or -1.
 */
static int selected_category(void)
{
    const struct Node *n = (struct Node *)ui_get(list, LISTBROWSER_SelectedNode);
    int c;

    if (!n) return -1;
    for (c = 0; c < MAIN_COUNT; c++) {
        if (categories[c].node == n) return c;
    }
    return -1;
}

/**
 * @brief The entry that is selected in the list.
 * @return The entry; NULL also for a category.
 */
static const Entry *selected(void)
{
    struct Node *n = (struct Node *)ui_get(list, LISTBROWSER_SelectedNode);
    const Entry *e = NULL;

    if (n) GetListBrowserNodeAttrs(n, LBNA_UserData, (ULONG)&e, TAG_DONE);
    return e;
}

/** @brief Ghost the buttons that need a selected entry. */
static void update_buttons(void)
{
    BOOL off = selected() == NULL;

    SetGadgetAttrs((struct Gadget *)edit, win, NULL, GA_Disabled, off, TAG_DONE);
    SetGadgetAttrs((struct Gadget *)del, win, NULL, GA_Disabled, off, TAG_DONE);
}

/**
 * @brief Show the nodes in the list again after a change.
 * @param n The node to be selected or NULL.
 * @param top The first line that was visible.
 */
static void attach(struct Node *n, ULONG top)
{
    struct Gadget *g = (struct Gadget *)list;

    SetGadgetAttrs(g, win, NULL, LISTBROWSER_Labels, (ULONG)&nodes, TAG_DONE);
    SetGadgetAttrs(g, win, NULL, LISTBROWSER_Top, top,
                   n ? LISTBROWSER_SelectedNode : LISTBROWSER_Selected, n ? (ULONG)n : ~0UL, TAG_DONE);
    /* the class counts the lines, there is no tag for a node before OS4 */
    if (n) SetGadgetAttrs(g, win, NULL, LISTBROWSER_MakeVisible, ui_get(list, LISTBROWSER_Selected), TAG_DONE);
    update_buttons();
}

/** @brief Take the nodes out of the list, before they are changed. */
static void detach(void)
{
    SetGadgetAttrs((struct Gadget *)list, win, NULL, LISTBROWSER_Labels, ~0UL, TAG_DONE);
}

/**
 * @brief Add the nodes of a category and of its entries.
 * @param c The category, an enum MainCategory.
 * @param file Name of the file to be selected.
 * @param[in,out] sel Becomes the node of this file, if it is here.
 * @return FALSE if there is no memory.
 */
static BOOL add_category(int c, const char *file, struct Node **sel)
{
    static const LONG notes[] = { -1, MSG_NOTE_HIDDEN, MSG_NOTE_MISSING, MSG_NOTE_FAULTY };
    const Entry *e;
    struct Node *n;

    for (e = entries; e && e->category != c; e = e->next);
    if (!e) return TRUE;        /* like in the start menu: no empty categories */
    for (; e; e = e->next) {
        if (e->category == c && !latin1_icmp(e->file, file)) categories[c].open = TRUE;
    }
    n = AllocListBrowserNode(COL_COUNT,
        LBNA_Generation, 1,
        LBNA_Flags, LBFLG_HASCHILDREN | (categories[c].open ? LBFLG_SHOWCHILDREN : 0),
        LBNA_UserData, 0,
        LBNA_Column, COL_NAME, LBNCA_Text, (ULONG)S(MSG_CAT_FIRST + c),
        TAG_DONE);
    if (!n) return FALSE;
    AddTail(&nodes, n);
    categories[c].node = n;
    for (e = entries; e; e = e->next) {
        if (e->category != c) continue;
        n = AllocListBrowserNode(COL_COUNT,
            LBNA_Generation, 2,
            LBNA_Flags, categories[c].open ? 0 : LBFLG_HIDDEN,
            LBNA_UserData, (ULONG)e,
            LBNA_Column, COL_NAME, LBNCA_Text, (ULONG)e->name,
            LBNA_Column, COL_COMMAND, LBNCA_Text, (ULONG)e->command,
            LBNA_Column, COL_NOTE, LBNCA_Text, (ULONG)(e->note ? S(notes[e->note]) : ""),
            TAG_DONE);
        if (!n) return FALSE;
        AddTail(&nodes, n);
        if (!latin1_icmp(e->file, file)) *sel = n;
    }
    return TRUE;
}

/**
 * @brief Read the drawer again and show it as a tree.
 *
 * The categories are sorted by their translated names, the entries by theirs
 * (entries_read()). Categories stay open or closed as they were.
 *
 * @param file Name of the file to be selected, "" for none. Its category is
 *             opened.
 */
static void show_entries(const char *file)
{
    int order[MAIN_COUNT], i;
    ULONG top = ui_get(list, LISTBROWSER_Top);
    struct Node *sel = NULL;
    LONG error;

    /* the nodes point to the texts of the entries */
    detach();
    FreeListBrowserList(&nodes);
    NewList(&nodes);
    for (i = 0; i < MAIN_COUNT; i++) categories[i].node = NULL;
    error = entries_read(langs, nlangs, &entries);
    ui_categories(order);
    for (i = 0; i < MAIN_COUNT; i++) {
        if (!add_category(order[i], file, &sel)) {
            error = ERROR_NO_FREE_STORE;
            break;
        }
    }
    attach(sel, top);
    if (error) ui_dos_error(win, DRAWER, error);
}

/**
 * @brief Find out which categories the user has opened or closed.
 *
 * The class changes only the flag of the node when the arrow is clicked. The
 * event does not tell this reliably (experience from TinyDev), so all are
 * compared. If the selected entry has disappeared this way, its category
 * is selected instead: nobody shall delete what is not visible.
 *
 * @return TRUE if there was a change.
 */
static BOOL sync_categories(void)
{
    const Entry *e = selected();
    BOOL changed = FALSE;
    int c;

    for (c = 0; c < MAIN_COUNT; c++) {
        ULONG flags = 0;
        BOOL open;

        if (!categories[c].node) continue;
        GetListBrowserNodeAttrs(categories[c].node, LBNA_Flags, (ULONG)&flags, TAG_DONE);
        open = (flags & LBFLG_SHOWCHILDREN) != 0;
        if (open != categories[c].open) changed = TRUE;
        categories[c].open = open;
    }
    if (e && !categories[e->category].open)
        SetGadgetAttrs((struct Gadget *)list, win, NULL,
                       LISTBROWSER_SelectedNode, (ULONG)categories[e->category].node, TAG_DONE);
    return changed;
}

/**
 * @brief Open or close a category.
 * @param c The category.
 */
static void toggle_category(int c)
{
    ULONG top = ui_get(list, LISTBROWSER_Top);

    detach();
    categories[c].open = !categories[c].open;
    if (categories[c].open) ShowListBrowserNodeChildren(categories[c].node, 1);
    else HideListBrowserNodeChildren(categories[c].node);
    attach(categories[c].node, top);
}

/**
 * @brief Open the dialog for an entry.
 * @param e The entry, NULL for a new one.
 * @param drop A dropped file for a new entry, or NULL.
 */
static void edit_file(const Entry *e, const Drop *drop)
{
    char file[FILE_SIZE];

    file[0] = 0;
    if (e) strncat(file, e->file, sizeof file - 1);
    if (edit_entry(window, win, langs, nlangs, file, drop)) show_entries(file);
}

/**
 * @brief Open the dialog for the next dropped icon.
 *
 * If there is an entry for the program, that one is edited.
 *
 * @return FALSE if no icon is waiting.
 */
static BOOL handle_drop(void)
{
    static Drop drop;
    const Entry *e;

    if (!drops_next(DROP_MAIN, &drop)) return FALSE;
    if (drop.kind == DROP_OTHER) {
        DisplayBeep(win->WScreen);
        return TRUE;
    }
    if ((e = entries_find(entries, drop.path))) edit_file(e, NULL);
    else edit_file(NULL, &drop);
    return TRUE;
}

/**
 * @brief Open the dialog that another program or the arguments ask for.
 * @return FALSE if there is no message.
 */
static BOOL handle_message(void)
{
    struct EntryMessage *m = (struct EntryMessage *)GetMsg(&port);
    const Entry *e;

    if (!m) return FALSE;
    show_entries(m->file);      /* it may be new */
    e = selected();
    if (e && !latin1_icmp(e->file, m->file)) edit_file(e, NULL);
    else DisplayBeep(win->WScreen);
    FreeVec(m);
    return TRUE;
}

/** @brief Remove the public port and forget the messages that came too late. */
static void remove_port(void)
{
    struct Message *m;

    Forbid();
    RemPort(&port);
    while ((m = GetMsg(&port))) FreeVec(m);
    Permit();
    if (port_signal) FreeSignal(port.mp_SigBit);
}

/**
 * @brief Find the entry that is to be selected after another one was deleted.
 * @param gone The entry that is deleted.
 * @param[out] file Name of the next file of the same category, or else of the
 *                  previous one; "" if there is none. Room for #FILE_SIZE.
 */
static void find_neighbour(const Entry *gone, char *file)
{
    const Entry *e, *found = NULL;
    BOOL after = FALSE;

    for (e = entries; e; e = e->next) {
        if (e == gone) {
            after = TRUE;
        } else if (e->category == gone->category) {
            found = e;
            if (after) break;
        }
    }
    file[0] = 0;
    if (found) strncat(file, found->file, FILE_SIZE - 1);
}

/** @brief Delete the selected entry, if the user agrees. */
static void delete_file(void)
{
    const Entry *e = selected();
    char next[FILE_SIZE];
    LONG answer;

    if (!e) return;
    find_neighbour(e, next);
    SetAttrs(window, WA_BusyPointer, TRUE, TAG_DONE);
    answer = ui_ask(win, MSG_ASK_DELETE, MSG_REQ_DELETE, e->name, e->file);
    if (answer == 1 && !DeleteFile((STRPTR)e->file)) {
        ui_dos_error(win, e->file, IoErr());
        answer = 0;
    }
    SetAttrs(window, WA_BusyPointer, FALSE, TAG_DONE);
    if (answer == 1) show_entries(next);
}

/** @brief Edit the selected entry, or open or close the selected category. */
static void activate(void)
{
    const Entry *e = selected();
    int c = selected_category();

    if (e) edit_file(e, NULL);
    else if (c >= 0) toggle_category(c);
}

/**
 * @brief Make the contents of the window.
 * @return The root group or NULL.
 */
static Object *build(void)
{
    static const struct {
        WORD width;     /* percent */
        WORD title;
    } layout[COL_COUNT] = {
        { 42, MSG_COL_NAME }, { 40, MSG_COL_COMMAND }, { 18, MSG_COL_NOTE }
    };
    int i;

    for (i = 0; i < COL_COUNT; i++) {
        columns[i].ci_Width = layout[i].width;
        columns[i].ci_Title = (STRPTR)S(layout[i].title);
    }
    columns[COL_COUNT].ci_Width = -1;
    columns[COL_COUNT].ci_Title = (STRPTR)~0;
    columns[COL_COUNT].ci_Flags = ~0UL;
    list = NewObject(LISTBROWSER_GetClass(), NULL,
        GA_ID, ID_LIST,
        GA_RelVerify, TRUE,
        GA_TabCycle, TRUE,
        LISTBROWSER_ColumnInfo, (ULONG)columns,
        LISTBROWSER_ColumnTitles, TRUE,
        LISTBROWSER_Labels, (ULONG)&nodes,
        LISTBROWSER_Hierarchical, TRUE,
        LISTBROWSER_ShowSelected, TRUE,
        LISTBROWSER_Selected, -1,
        LISTBROWSER_MinVisible, 6,
        TAG_DONE);
    edit = ui_button(ID_EDIT, MSG_EDIT);
    del = ui_button(ID_DELETE, MSG_DELETE);

    return NewObject(LAYOUT_GetClass(), NULL, UI_ROOT_GROUP,
        LAYOUT_AddChild, (ULONG)list,
        LAYOUT_AddChild, (ULONG)NewObject(LAYOUT_GetClass(), NULL,
            LAYOUT_Orientation, LAYOUT_ORIENT_HORIZ,
            LAYOUT_AddChild, (ULONG)ui_button(ID_ADD, MSG_ADD),
            CHILD_WeightedWidth, 0,
            LAYOUT_AddChild, (ULONG)edit,
            CHILD_WeightedWidth, 0,
            LAYOUT_AddChild, (ULONG)del,
            CHILD_WeightedWidth, 0,
            LAYOUT_AddChild, (ULONG)ui_filler(),
            LAYOUT_AddChild, (ULONG)ui_button(ID_CLOSE, MSG_CLOSE),
            CHILD_WeightedWidth, 0,
            TAG_DONE),
        CHILD_WeightedHeight, 0,
        TAG_DONE);
}

/**
 * @brief Handle the waiting events of the window.
 * @return FALSE if the program shall end.
 */
static BOOL handle(void)
{
    ULONG result, event;
    UWORD code;
    BOOL changed;

    while ((result = DoMethod(window, WM_HANDLEINPUT, (ULONG)&code)) != WMHI_LASTMSG) {
        ULONG id = 0;

        switch (result & WMHI_CLASSMASK) {
        case WMHI_CLOSEWINDOW:
            return FALSE;
        case WMHI_VANILLAKEY:
            switch (result & WMHI_KEYMASK) {
            case KEY_ESC: return FALSE;
            case KEY_RETURN: activate(); break;
            case KEY_DEL: id = ID_DELETE; break;
            }
            break;
        case WMHI_GADGETUP:
            id = result & WMHI_GADGETMASK;
            break;
        }
        switch (id) {
        case ID_LIST:
            /* read first, and no double click on the arrow of a category */
            event = ui_get(list, LISTBROWSER_RelEvent);
            changed = sync_categories();
            update_buttons();
            if (!changed && (event & LBRE_DOUBLECLICK)) activate();
            break;
        case ID_ADD: edit_file(NULL, NULL); break;
        case ID_EDIT: if (selected()) edit_file(selected(), NULL); break;
        case ID_DELETE: delete_file(); break;
        case ID_CLOSE: return FALSE;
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
    struct Screen *screen = LockPubScreen(NULL);
    LONG width = 480, height = 160;
    Object *root;
    ULONG got;

    if (screen) {
        /* room for 70 characters and 16 lines, if the screen has it */
        width = screen->RastPort.TxWidth * 70;
        height = screen->RastPort.TxHeight * 16;
        if (width > screen->Width * 9 / 10) width = screen->Width * 9 / 10;
        if (height > screen->Height * 7 / 10) height = screen->Height * 7 / 10;
        UnlockPubScreen(NULL, screen);
    }
    if (!(root = build())) return FALSE;
    window = NewObject(WINDOW_GetClass(), NULL,
        WA_Title,           (ULONG)S(MSG_TITLE),
        WA_Activate,        TRUE,
        WA_DepthGadget,     TRUE,
        WA_DragBar,         TRUE,
        WA_CloseGadget,     TRUE,
        WA_SizeGadget,      TRUE,
        WA_InnerWidth,      width,
        WA_InnerHeight,     height,
        WA_IDCMP,           IDCMP_VANILLAKEY,
        WINDOW_Position,    WPOS_CENTERSCREEN,
        WINDOW_ParentGroup, (ULONG)root,
        TAG_DONE);
    if (!window) {
        DisposeObject(root);
        return FALSE;
    }
    if ((win = (struct Window *)DoMethod(window, WM_OPEN))) {
        struct AppWindow *app = drops_add(win, DROP_MAIN);

        show_entries("");
        for (;;) {
            /* before waiting: a dialog may have taken the signal and left icons in the queue */
            got = SetSignal(0, SIGBREAKF_CTRL_C);
            while (!(got & SIGBREAKF_CTRL_C) && (handle_message() || handle_drop()))
                got = SetSignal(0, SIGBREAKF_CTRL_C);
            if (got & SIGBREAKF_CTRL_C) break;
            got = Wait(ui_get(window, WINDOW_SigMask) | drops_signal() | port_signal |
                       SIGBREAKF_CTRL_C | SIGBREAKF_CTRL_F);
            if (got & SIGBREAKF_CTRL_F) {
                WindowToFront(win);
                ActivateWindow(win);
            }
            if ((got & SIGBREAKF_CTRL_C) || !handle()) break;
        }
        drops_remove(app);
    }
    DisposeObject(window);
    if (!win) return FALSE;
    win = NULL;
    return TRUE;
}

/**
 * @brief Program start, from the Shell or the Workbench.
 * @param argc Number of arguments, 0 when started from the Workbench.
 * @param argv Unused, the arguments are read with ReadArgs().
 * @return A DOS return code.
 */
int main(int argc, char **argv)
{
    struct RDArgs *rda = NULL;
    LONG args[2] = { 0 };
    const char *drawer = DRAWER;
    BPTR lock, old;
    int rc = RETURN_FAIL;

    if (argc > 0 && !(rda = ReadArgs((STRPTR)"DRAWER,ENTRY/K", args, NULL))) {
        PrintFault(IoErr(), (STRPTR)APPNAME);
        return RETURN_ERROR;
    }
    if (args[0]) drawer = (const char *)args[0];
    if (single_instance((const char *)args[1])) {
        NewList(&nodes);
        locale_open();
        nlangs = locale_languages(langs, MAX_LANGS);
        if (ui_open()) {
            if ((lock = lock_drawer(drawer))) {
                old = CurrentDir(lock);
                drops_open();
                if (run()) rc = RETURN_OK;
                else ui_ask(NULL, MSG_ERR_WINDOW, MSG_REQ_OK, NULL, NULL);
                drops_close();
                FreeListBrowserList(&nodes);
                entries_free();
                CurrentDir(old);
                UnLock(lock);
            } else {
                ui_dos_error(NULL, drawer, IoErr());
            }
        }
        ui_close();
        locale_close();
        remove_port();
    } else {
        rc = RETURN_OK;
    }
    if (rda) FreeArgs(rda);
    return rc;
}
