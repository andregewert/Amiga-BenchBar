/**
 * @file search.c
 * @brief Window that searches drawers for known programs and enters the
 *        checked ones.
 *
 * The search (progscan.h) runs one drawer at a time between the events of the
 * window, so the window can be used and closed meanwhile. All programs found are checked
 * at first; the listbrowser changes the check marks itself.
 */
#include <exec/types.h>
#include <exec/lists.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <intuition/intuition.h>
#include <intuition/gadgetclass.h>
#include <classes/window.h>
#include <gadgets/button.h>
#include <gadgets/layout.h>
#include <gadgets/listbrowser.h>
#include <images/bevel.h>
#include <libraries/asl.h>

#include <proto/asl.h>
#include <proto/button.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/layout.h>
#include <proto/listbrowser.h>
#include <proto/utility.h>
#include <proto/window.h>
#include <clib/alib_protos.h>

#include <string.h>

#include "deskfile.h"
#include "deskio.h"
#include "deskprog.h"
#include "desktop.h"
#include "locale.h"
#include "natsort.h"
#include "progscan.h"
#include "search.h"
#include "ui.h"

#define STATUS_SIZE  300    /**< longest text of the status line, with NUL */
#define STATUS_TICKS 10     /**< shortest time between two changes of it (1/50 s) */

/** The gadgets that can be operated. */
enum GadgetId {
    ID_FOUND = 1,   /**< the programs */
    ID_ALL,         /**< check all */
    ID_NONE,        /**< check none */
    ID_MORE,        /**< search another drawer */
    ID_ENTER,       /**< enter the checked ones */
    ID_CANCEL       /**< Cancel */
};

/** The columns of the list. */
enum Column {
    COL_NAME,       /**< check mark and name */
    COL_CATEGORY,   /**< category */
    COL_PATH,       /**< path of the program */
    COL_COUNT       /**< number of columns */
};

/** A program that was found. */
typedef struct Hit {
    struct Hit *next;   /**< the next one, sorted by name */
    struct Node *node;  /**< its line */
    const char *name;   /**< its displayed name */
    int category;       /**< its enum MainCategory */
    char path[1];       /**< its path, behind it the name */
} Hit;

static ProgScan *scan;          /**< the search */
static Hit *hits;               /**< the programs, each from AllocVec() */
static struct List nodes;       /**< their lines */
static LONG found;              /**< their number */
static LONG present;            /**< known programs that have an entry */
static BOOL running;            /**< whether there are drawers to be read */
static BOOL detached;           /**< whether the list has no lines at the moment */
static struct Window *win;      /**< the window, while it is open */
static Object *list;            /**< the list */
static Object *status;          /**< the status line */
static Object *enter;           /**< button to enter the programs */
static Object *all;             /**< button to check all */
static Object *none;            /**< button to check none */
static char status_text[STATUS_SIZE];           /**< what the status line shows */
static struct ColumnInfo columns[COL_COUNT + 1];    /**< changed by the gadget */

/** @brief Take the lines out of the list, before they are changed. */
static void detach(void)
{
    if (!detached) SetGadgetAttrs((struct Gadget *)list, win, NULL, LISTBROWSER_Labels, ~0UL, TAG_DONE);
    detached = TRUE;
}

/** @brief Show the lines again. */
static void attach(void)
{
    BOOL off = !hits;

    if (!detached) return;
    SetGadgetAttrs((struct Gadget *)list, win, NULL, LISTBROWSER_Labels, (ULONG)&nodes, TAG_DONE);
    detached = FALSE;
    SetGadgetAttrs((struct Gadget *)enter, win, NULL, GA_Disabled, off, TAG_DONE);
    SetGadgetAttrs((struct Gadget *)all, win, NULL, GA_Disabled, off, TAG_DONE);
    SetGadgetAttrs((struct Gadget *)none, win, NULL, GA_Disabled, off, TAG_DONE);
}

/**
 * @brief Add a program to the list, a ProgscanUse.
 * @param result An enum ProgscanResult.
 * @param path Its path.
 * @param name Its displayed name.
 * @param category Its enum MainCategory.
 * @param data Set to TRUE if there is no memory, a BOOL.
 * @return FALSE to stop.
 */
static BOOL add_hit(int result, const char *path, const char *name, int category, void *data)
{
    Hit **place = &hits, *h;
    struct Node *before = NULL;
    size_t n = strlen(path);

    if (result == PROGSCAN_PRESENT) {
        /* a drawer that was searched twice: it is only in this list */
        for (h = hits; h && latin1_icmp(h->path, path); h = h->next) ;
        if (!h) present++;
        return TRUE;
    }
    if (result != PROGSCAN_KNOWN) return TRUE;
    if (!(h = AllocVec(sizeof *h + n + 1 + strlen(name), MEMF_ANY))) {
        *(BOOL *)data = TRUE;
        return FALSE;
    }
    strcpy(h->path, path);
    h->name = strcpy(h->path + n + 1, name);
    h->category = category;
    h->node = AllocListBrowserNode(COL_COUNT,
        LBNA_CheckBox, TRUE,
        LBNA_Checked, TRUE,
        LBNA_Column, COL_NAME, LBNCA_Text, (ULONG)h->name,
        LBNA_Column, COL_CATEGORY, LBNCA_Text, (ULONG)S(MSG_CAT_FIRST + category),
        LBNA_Column, COL_PATH, LBNCA_Text, (ULONG)h->path,
        TAG_DONE);
    if (!h->node) {
        FreeVec(h);
        *(BOOL *)data = TRUE;
        return FALSE;
    }
    while (*place && natural_compare((*place)->name, h->name) <= 0) {
        before = (*place)->node;
        place = &(*place)->next;
    }
    h->next = *place;
    *place = h;
    detach();
    Insert(&nodes, h->node, before);
    found++;
    return TRUE;
}

/** @brief Free the programs. The list must not have the lines any more. */
static void free_hits(void)
{
    Hit *h;

    FreeListBrowserList(&nodes);
    NewList(&nodes);
    while ((h = hits)) {
        hits = h->next;
        FreeVec(h);
    }
    found = present = 0;
}

/**
 * @brief Width of a text in the font of the screen.
 * @param text The text.
 * @return Its width in pixels.
 */
static LONG text_width(const char *text)
{
    struct IntuiText it = { 0 };

    it.ITextFont = win->WScreen->Font;
    it.IText = (UBYTE *)text;
    return IntuiTextLength(&it);
}

/**
 * @brief Show the drawer that is searched or the result.
 *
 * Paths that are too long lose their beginning.
 */
static void show_status(void)
{
    static char path[DESKPROG_PATH + 4];
    static struct DateStamp last;
    LONG room = ((struct Gadget *)status)->Width - 8;
    struct DateStamp now;

    DateStamp(&now);
    if (running) {
        /* not for each drawer: drawing takes longer than reading some of them */
        if (now.ds_Minute == last.ds_Minute && now.ds_Tick - last.ds_Tick < STATUS_TICKS &&
            now.ds_Tick >= last.ds_Tick)
            return;
        strcpy(path, progscan_path(scan));
        SNPrintf((STRPTR)status_text, STATUS_SIZE, (STRPTR)S(MSG_SEARCHING), (ULONG)path);
        while (text_width(status_text) > room && strlen(path) > 8) {
            /* "..." and the rest without its first four characters */
            memmove(path + 3, path + 7, strlen(path + 7) + 1);
            memcpy(path, "...", 3);
            SNPrintf((STRPTR)status_text, STATUS_SIZE, (STRPTR)S(MSG_SEARCHING), (ULONG)path);
        }
    } else {
        SNPrintf((STRPTR)status_text, STATUS_SIZE, (STRPTR)S(MSG_FOUND), found, present);
    }
    last = now;
    SetGadgetAttrs((struct Gadget *)status, win, NULL, GA_Text, (ULONG)status_text, TAG_DONE);
}

/**
 * @brief Let the user choose a drawer and add it to the search.
 * @param parent The window of the requester.
 * @return FALSE if the user cancelled or the drawer cannot be read.
 */
static BOOL choose_drawer(struct Window *parent)
{
    static char drawer[DESKPROG_PATH];      /* starts where the last one ended */
    struct FileRequester *fr = AllocAslRequestTags(ASL_FileRequest, TAG_DONE);
    BOOL ok = FALSE;
    LONG error;

    if (!fr) return FALSE;
    if (!*drawer) {
        struct Process *self = (struct Process *)FindTask(NULL);
        APTR old = self->pr_WindowPtr;
        BPTR lock;

        self->pr_WindowPtr = (APTR)-1;
        lock = Lock((STRPTR)"Work:", ACCESS_READ);
        self->pr_WindowPtr = old;
        strcpy(drawer, lock ? "Work:" : "SYS:");
        if (lock) UnLock(lock);
    }
    if (AslRequestTags(fr, ASLFR_Window, (ULONG)parent, ASLFR_SleepWindow, TRUE,
                       ASLFR_TitleText, (ULONG)S(MSG_ASL_SEARCH), ASLFR_InitialDrawer, (ULONG)drawer,
                       ASLFR_DrawersOnly, TRUE, TAG_DONE) &&
        strlen((char *)fr->fr_Drawer) < sizeof drawer) {
        strcpy(drawer, (char *)fr->fr_Drawer);
        if ((error = progscan_add(scan, drawer))) ui_dos_error(parent, drawer, error);
        else ok = running = TRUE;
    }
    FreeAslRequest(fr);
    return ok;
}

/**
 * @brief Check all programs or none.
 * @param on Whether to check them.
 */
static void check_all(BOOL on)
{
    const Hit *h;

    detach();
    for (h = hits; h; h = h->next) SetListBrowserNodeAttrs(h->node, LBNA_Checked, on, TAG_DONE);
    attach();
}

/**
 * @brief Write the desktop files of the checked programs.
 * @param text Buffer for two texts of DESKIO_MAX characters with NUL.
 * @param[out] file Name of the last one.
 * @return Whether files were written.
 */
static BOOL enter_programs(char *text, char *file)
{
    static char path[DESKPROG_PATH], target[DESKPROG_FILE];
    BOOL written = FALSE;
    const Hit *h;

    for (h = hits; h; h = h->next) {
        ULONG on = 0;
        LONG error;

        GetListBrowserNodeAttrs(h->node, LBNA_Checked, (ULONG)&on, TAG_DONE);
        if (!on) continue;
        strcpy(path, h->path);
        deskprog_use_sys(path);
        *target = 0;
        if ((error = deskprog_write(path, PROG_FILE, h->name, h->category, text, target))) {
            /* the next ones would most likely fail, too */
            ui_dos_error(win, h->name, error);
            break;
        }
        strcpy(file, target);
        written = TRUE;
    }
    return written;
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
        { 32, MSG_COL_NAME }, { 20, MSG_COL_CATEGORY }, { 48, MSG_COL_PATH }
    };
    int i;

    for (i = 0; i < COL_COUNT; i++) {
        columns[i].ci_Width = layout[i].width;
        columns[i].ci_Title = (STRPTR)S(layout[i].title);
        columns[i].ci_Flags = 0;
    }
    columns[COL_COUNT].ci_Width = -1;
    columns[COL_COUNT].ci_Title = (STRPTR)~0;
    columns[COL_COUNT].ci_Flags = ~0UL;
    detached = FALSE;
    status_text[0] = 0;
    list = NewObject(LISTBROWSER_GetClass(), NULL,
        GA_ID, ID_FOUND,
        GA_RelVerify, TRUE,
        GA_TabCycle, TRUE,
        LISTBROWSER_ColumnInfo, (ULONG)columns,
        LISTBROWSER_ColumnTitles, TRUE,
        LISTBROWSER_Labels, (ULONG)&nodes,
        LISTBROWSER_ShowSelected, TRUE,
        LISTBROWSER_Selected, -1,
        LISTBROWSER_MinVisible, 6,
        TAG_DONE);
    status = NewObject(BUTTON_GetClass(), NULL,
        GA_ReadOnly, TRUE,
        GA_Text, (ULONG)status_text,
        BUTTON_BevelStyle, BVS_NONE,
        BUTTON_Justification, BCJ_LEFT,
        TAG_DONE);
    all = ui_button(ID_ALL, MSG_ALL);
    none = ui_button(ID_NONE, MSG_NONE);
    enter = ui_button(ID_ENTER, MSG_ENTER);
    if (all) SetAttrs(all, GA_Disabled, TRUE, TAG_DONE);
    if (none) SetAttrs(none, GA_Disabled, TRUE, TAG_DONE);
    if (enter) SetAttrs(enter, GA_Disabled, TRUE, TAG_DONE);

    return NewObject(LAYOUT_GetClass(), NULL, UI_ROOT_GROUP,
        LAYOUT_AddChild, (ULONG)list,
        LAYOUT_AddChild, (ULONG)status,
        CHILD_WeightedHeight, 0,
        LAYOUT_AddChild, (ULONG)NewObject(LAYOUT_GetClass(), NULL,
            LAYOUT_Orientation, LAYOUT_ORIENT_HORIZ,
            LAYOUT_AddChild, (ULONG)enter,
            CHILD_WeightedWidth, 0,
            LAYOUT_AddChild, (ULONG)ui_filler(),
            LAYOUT_AddChild, (ULONG)all,
            CHILD_WeightedWidth, 0,
            LAYOUT_AddChild, (ULONG)none,
            CHILD_WeightedWidth, 0,
            LAYOUT_AddChild, (ULONG)ui_button(ID_MORE, MSG_MORE),
            CHILD_WeightedWidth, 0,
            LAYOUT_AddChild, (ULONG)ui_filler(),
            LAYOUT_AddChild, (ULONG)ui_button(ID_CANCEL, MSG_CANCEL),
            CHILD_WeightedWidth, 0,
            TAG_DONE),
        CHILD_WeightedHeight, 0,
        TAG_DONE);
}

/**
 * @brief Handle the waiting events of the window.
 * @param window Its object.
 * @param text See enter_programs().
 * @param[out] file See enter_programs().
 * @return -1 to go on, else whether files were written.
 */
static LONG handle(Object *window, char *text, char *file)
{
    ULONG result;
    UWORD code;

    while ((result = DoMethod(window, WM_HANDLEINPUT, (ULONG)&code)) != WMHI_LASTMSG) {
        ULONG id = 0;

        switch (result & WMHI_CLASSMASK) {
        case WMHI_CLOSEWINDOW:
            return FALSE;
        case WMHI_VANILLAKEY:
            if ((result & WMHI_KEYMASK) == KEY_ESC) return FALSE;
            if ((result & WMHI_KEYMASK) == KEY_RETURN && hits) id = ID_ENTER;
            break;
        case WMHI_GADGETUP:
            id = result & WMHI_GADGETMASK;
            break;
        }
        switch (id) {
        case ID_ALL: check_all(TRUE); break;
        case ID_NONE: check_all(FALSE); break;
        case ID_MORE: choose_drawer(win); break;
        case ID_ENTER: return enter_programs(text, file);
        case ID_CANCEL: return FALSE;
        }
    }
    return -1;
}

/**
 * @brief Search the next drawer and show what was found.
 * @param[in,out] no_memory See add_hit().
 */
static void search_next(BOOL *no_memory)
{
    LONG error;
    int step = progscan_step(scan, &error);

    if (step == PROGSCAN_FAILED) {
        if (*no_memory) error = ERROR_NO_FREE_STORE;
        *no_memory = FALSE;
        ui_dos_error(win, progscan_path(scan), error);
    }
    /* drawers that cannot be read are left out without a requester for each */
    if (step == PROGSCAN_END || step == PROGSCAN_FAILED) running = FALSE;
    attach();
    show_status();
}

/**
 * @brief Open the window and wait until it is closed.
 * @param parent See search_programs().
 * @param parent_win See search_programs().
 * @param text See enter_programs().
 * @param[out] file See enter_programs().
 * @param[in,out] no_memory See add_hit().
 * @return Whether files were written.
 */
static BOOL run(Object *parent, struct Window *parent_win, char *text, char *file, BOOL *no_memory)
{
    Object *root = build(), *window;
    LONG result = FALSE;
    UWORD code;

    if (!root) return FALSE;
    window = NewObject(WINDOW_GetClass(), NULL,
        WA_Title,           (ULONG)S(MSG_TITLE_SEARCH),
        WA_Activate,        TRUE,
        WA_DepthGadget,     TRUE,
        WA_DragBar,         TRUE,
        WA_CloseGadget,     TRUE,
        WA_SizeGadget,      TRUE,
        WA_InnerWidth,      parent_win->Width * 9 / 10,
        WA_InnerHeight,     parent_win->Height * 8 / 10,
        WA_IDCMP,           IDCMP_VANILLAKEY,
        WINDOW_RefWindow,   (ULONG)parent_win,
        WINDOW_Position,    WPOS_CENTERWINDOW,
        WINDOW_ParentGroup, (ULONG)root,
        TAG_DONE);
    if (!window) {
        DisposeObject(root);
        return FALSE;
    }
    if ((win = (struct Window *)DoMethod(window, WM_OPEN))) {
        ULONG mask = ui_get(window, WINDOW_SigMask) | ui_get(parent, WINDOW_SigMask) |
                     SIGBREAKF_CTRL_C | SIGBREAKF_CTRL_F;

        do {
            /* while searching, only look whether there are events */
            ULONG got = running ? SetSignal(0, mask) & mask : Wait(mask);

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
            result = handle(window, text, file);
            if (result < 0 && running) search_next(no_memory);
        } while (result < 0);
    } else {
        ui_ask(parent_win, MSG_ERR_WINDOW, MSG_REQ_OK, NULL, NULL);
    }
    DisposeObject(window);
    win = NULL;
    return result > 0;
}

/**
 * @brief Tell the user about the first faulty line of the lists, a ProgscanFaulty.
 * @param file Path of the list.
 * @param line Number of the line.
 * @param data Unused.
 */
static void show_faulty(const char *file, LONG line, void *data)
{
    static BOOL shown;

    if (!shown) ui_ask(NULL, MSG_ERR_LINE, MSG_REQ_OK, file, (const char *)line);
    shown = TRUE;
}

BOOL search_programs(Object *parent, struct Window *parent_win, char *file)
{
    char *text = AllocVec(2 * (DESKIO_MAX + 1), MEMF_ANY);
    BOOL written = FALSE, no_memory = FALSE;
    const char *name = APPNAME;
    LONG error = 0;

    NewList(&nodes);
    running = FALSE;
    SetAttrs(parent, WA_BusyPointer, TRUE, TAG_DONE);
    if (!text || !(scan = progscan_new(FALSE, add_hit, show_faulty, &no_memory))) {
        error = ERROR_NO_FREE_STORE;
    } else if (!(error = progscan_lists(scan, &name))) {
        name = DESKPROG_DRAWER;
        error = progscan_entries(scan, text);
    }
    if (error) ui_dos_error(parent_win, name, error);
    else if (choose_drawer(parent_win)) written = run(parent, parent_win, text, file, &no_memory);
    free_hits();
    progscan_free(scan);
    scan = NULL;
    if (text) FreeVec(text);
    SetAttrs(parent, WA_BusyPointer, FALSE, TAG_DONE);
    return written;
}
