/**
 * @file editwin.c
 * @brief Dialog for one desktop file.
 *
 * Only the keys whose gadgets were changed are written, see deskfile.h. The
 * name and the icon can be translated: the dialog shows and changes the line
 * for the user's language if there is one.
 *
 * An icon that is dropped on the row of the icon becomes the icon of the
 * entry, everywhere else it becomes the program.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <intuition/intuition.h>
#include <intuition/gadgetclass.h>
#include <classes/window.h>
#include <gadgets/checkbox.h>
#include <gadgets/chooser.h>
#include <gadgets/layout.h>
#include <gadgets/string.h>
#include <images/bevel.h>
#include <libraries/asl.h>

#include <proto/asl.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/layout.h>
#include <proto/window.h>
#include <clib/alib_protos.h>

#include <string.h>

#include "deskfile.h"
#include "deskio.h"
#include "desktop.h"
#include "editwin.h"
#include "entries.h"
#include "locale.h"
#include "natsort.h"
#include "ui.h"

#define NAME_SIZE 100   /**< longest name of a program, with NUL */
#define EXEC_SIZE 512   /**< longest command, with NUL; the limit of AppDb */
#define PATH_SIZE 256   /**< longest path, with NUL */

/** How a program is started, in the order of the chooser. */
enum Launch {
    LAUNCH_AUTO,        /**< AppDb decides */
    LAUNCH_WORKBENCH,   /**< like from its icon */
    LAUNCH_SHELL,       /**< like from the Shell */
    LAUNCH_COUNT        /**< number of values */
};

/** Values of X-Amiga-Launch, in the order of enum Launch. */
static const char *const launch_names[LAUNCH_COUNT] = { "", "Workbench", "Shell" };

/** What the gadgets show. */
typedef struct Fields {
    char name[NAME_SIZE];   /**< name of the program */
    char exec[EXEC_SIZE];   /**< command */
    char icon[PATH_SIZE];   /**< path of the icon or "" */
    LONG category;          /**< enum MainCategory */
    LONG launch;            /**< enum Launch */
    BOOL terminal;          /**< with a console window */
    BOOL show;              /**< shown in the menu */
    BOOL quick;             /**< shown in the quick launch area */
} Fields;

/** The gadgets that can be operated. */
enum GadgetId {
    ID_NAME = 1,    /**< name */
    ID_EXEC,        /**< command */
    ID_PROGRAM,     /**< choose the program */
    ID_ICON,        /**< icon */
    ID_PICTURE,     /**< choose the icon */
    ID_CATEGORY,    /**< category */
    ID_LAUNCH,      /**< kind of start */
    ID_TERMINAL,    /**< console window */
    ID_SHOW,        /**< show in the menu */
    ID_QUICK,       /**< show in the quick launch area */
    ID_OK,          /**< OK */
    ID_CANCEL       /**< Cancel */
};

static char *text;              /**< the file, DESKIO_MAX + 1 bytes */
static char *spare;             /**< buffer for the next change, the same size */
static char name_key[DESKFILE_KEY];     /**< key of the name, with language */
static char icon_key[DESKFILE_KEY];     /**< key of the icon, with language */
static Fields before;           /**< the values in the file */
static Fields now;              /**< the values in the gadgets */

static Object *g_name;          /**< string: name */
static Object *g_exec;          /**< string: command */
static Object *g_icon;          /**< string: icon */
static Object *icon_row;        /**< the group with g_icon, takes dropped icons */
static Object *g_category;      /**< chooser: category */
static Object *g_launch;        /**< chooser: kind of start */
static Object *g_terminal;      /**< checkbox: console window */
static Object *g_show;          /**< checkbox: show in the menu */
static Object *g_quick;         /**< checkbox: show in the quick launch area */
static STRPTR category_labels[MAIN_COUNT + 1];  /**< choices of g_category, sorted */
static int category_order[MAIN_COUNT];              /**< their values, enum MainCategory */
static STRPTR launch_labels[LAUNCH_COUNT + 1];  /**< choices of g_launch */

/**
 * @brief Test a key of the file for "true".
 * @param key The key.
 * @return Whether it is.
 */
static BOOL is_true(const char *key)
{
    char value[8];

    deskfile_get(text, key, value, sizeof value);
    return !strcmp(value, "true");
}

/**
 * @brief Read the values of the file.
 * @param langs The user's languages.
 * @param nlangs Their number.
 */
static void read_fields(const char *const *langs, int nlangs)
{
    static char value[EXEC_SIZE];
    Fields *f = &before;

    deskfile_key(text, "Name", langs, nlangs, name_key);
    deskfile_key(text, "Icon", langs, nlangs, icon_key);
    deskfile_get(text, name_key, f->name, sizeof f->name);
    deskfile_get(text, icon_key, f->icon, sizeof f->icon);
    deskfile_get(text, "Exec", f->exec, sizeof f->exec);
    deskfile_get(text, "Categories", value, sizeof value);
    f->category = deskfile_category(value);
    deskfile_get(text, "X-Amiga-Launch", value, sizeof value);
    for (f->launch = LAUNCH_COUNT - 1; f->launch > 0; f->launch--) {
        if (!latin1_icmp(value, launch_names[f->launch])) break;
    }
    f->terminal = is_true("Terminal");
    f->show = !is_true("NoDisplay") && !is_true("Hidden");
    f->quick = is_true("X-Amiga-QuickLaunch");
}

/**
 * @brief Change a key of the text.
 * @param key The key.
 * @param value The value; "" removes the key.
 * @return FALSE if the text gets too long.
 */
static BOOL set(const char *key, const char *value)
{
    char *t = spare;

    if (!deskfile_set(text, key, value, spare, DESKIO_MAX + 1)) return FALSE;
    spare = text;
    text = t;
    return TRUE;
}

/**
 * @brief Set TryExec to the new program if it named the old one.
 *
 * Otherwise the entry would vanish when the old program is deleted.
 *
 * @param program The new program.
 * @return FALSE if the text gets too long.
 */
static BOOL set_try_exec(const char *program)
{
    static char value[EXEC_SIZE], old[EXEC_SIZE], command[EXEC_SIZE];
    int nargs;

    if (!deskfile_get(text, "TryExec", value, sizeof value) ||
        desktop_exec(before.exec, "", old, command, EXEC_SIZE, &nargs) != DESKTOP_OK ||
        latin1_icmp(old, value))
        return TRUE;
    return set("TryExec", program);
}

/**
 * @brief Write the changed values into the text.
 * @param program Path of the program.
 * @return FALSE if the text gets too long.
 */
static BOOL apply_fields(const char *program)
{
    static char value[EXEC_SIZE], categories[EXEC_SIZE + 16];
    BOOL ok = TRUE;

    deskfile_get(text, "Type", value, sizeof value);
    if (!*value) ok = set("Type", "Application");
    if (ok && strcmp(now.name, before.name)) ok = set(name_key, now.name);
    if (ok && strcmp(now.exec, before.exec)) ok = set("Exec", now.exec) && set_try_exec(program);
    if (ok && strcmp(now.icon, before.icon)) ok = set(icon_key, now.icon);
    if (ok && now.category != before.category) {
        deskfile_get(text, "Categories", value, sizeof value);
        ok = deskfile_set_category(value, now.category, categories, sizeof categories) &&
             set("Categories", categories);
    }
    if (ok && now.launch != before.launch) ok = set("X-Amiga-Launch", launch_names[now.launch]);
    if (ok && now.terminal != before.terminal) ok = set("Terminal", now.terminal ? "true" : "");
    /* a new one has no position and comes last */
    if (ok && now.quick != before.quick)
        ok = set("X-Amiga-QuickLaunch", now.quick ? "true" : "") &&
             set("X-Amiga-QuickLaunchPosition", "");
    if (ok && now.show != before.show)
        ok = now.show ? set("NoDisplay", "") && set("Hidden", "") : set("NoDisplay", "true");
    return ok;
}

/**
 * @brief Copy the contents of a string gadget, without blanks at both ends.
 * @param o The gadget.
 * @param[out] out The buffer.
 * @param size Its size.
 */
static void copy_string(Object *o, char *out, LONG size)
{
    const char *s = (const char *)ui_get(o, STRINGA_TextVal);
    LONG n;

    while (*s == ' ') s++;
    n = strlen(s);
    while (n > 0 && s[n - 1] == ' ') n--;
    if (n >= size) n = size - 1;
    memcpy(out, s, n);
    out[n] = 0;
}

/**
 * @brief Check what the gadgets show and write the file.
 * @param win The dialog, for requesters.
 * @param file Name of the file, "" for a new one, see edit_entry().
 * @return FALSE if the user has to correct something (a requester was shown).
 */
static BOOL store(struct Window *win, char *file)
{
    static char program[EXEC_SIZE], command[EXEC_SIZE];
    char target[32];
    LONG error;
    int nargs;

    copy_string(g_name, now.name, sizeof now.name);
    copy_string(g_exec, now.exec, sizeof now.exec);
    copy_string(g_icon, now.icon, sizeof now.icon);
    now.category = category_order[ui_get(g_category, CHOOSER_Selected)];
    now.launch = ui_get(g_launch, CHOOSER_Selected);
    now.terminal = ui_get(g_terminal, CHECKBOX_Checked) != 0;
    now.show = ui_get(g_show, CHECKBOX_Checked) != 0;
    now.quick = ui_get(g_quick, CHECKBOX_Checked) != 0;

    if (!*now.name || !*now.exec) {
        ui_ask(win, MSG_ERR_EMPTY, MSG_REQ_OK, NULL, NULL);
        return FALSE;
    }
    if (desktop_exec(now.exec, now.name, program, command, EXEC_SIZE, &nargs) != DESKTOP_OK) {
        ui_ask(win, MSG_ERR_EXEC, MSG_REQ_OK, NULL, NULL);
        return FALSE;
    }
    if (!apply_fields(program)) {
        ui_dos_error(win, file, ERROR_OBJECT_TOO_LARGE);
        return FALSE;
    }
    before = now;
    if (!*file) {
        if (!entry_new_name(now.name, target)) {
            ui_dos_error(win, target, IoErr());
            return FALSE;
        }
    }
    if ((error = deskio_save(*file ? file : target, text))) {
        ui_dos_error(win, *file ? file : target, error);
        return FALSE;
    }
    if (!*file) strcpy(file, target);
    return TRUE;
}

/**
 * @brief Let the user choose a file.
 * @param win The dialog.
 * @param title Number of the title.
 * @param icons Whether .info files are shown.
 * @param[out] path The path, #PATH_SIZE bytes.
 * @return FALSE if the user cancelled.
 */
static BOOL choose(struct Window *win, LONG title, BOOL icons, char *path)
{
    static char drawer[PATH_SIZE] = "SYS:";     /* starts where the last one ended */
    struct FileRequester *fr = AllocAslRequestTags(ASL_FileRequest, TAG_DONE);
    BOOL ok = FALSE;

    if (!fr) return FALSE;
    if (AslRequestTags(fr, ASLFR_Window, (ULONG)win, ASLFR_SleepWindow, TRUE,
                       ASLFR_TitleText, (ULONG)S(title), ASLFR_InitialDrawer, (ULONG)drawer,
                       ASLFR_RejectIcons, !icons, TAG_DONE) &&
        *fr->fr_File && strlen((char *)fr->fr_Drawer) < PATH_SIZE) {
        strcpy(drawer, (char *)fr->fr_Drawer);
        strcpy(path, drawer);
        ok = AddPart((STRPTR)path, fr->fr_File, PATH_SIZE);
    }
    FreeAslRequest(fr);
    return ok;
}

/**
 * @brief Change the contents of a string gadget.
 * @param win The dialog.
 * @param o The gadget.
 * @param value The new contents.
 */
static void set_string(struct Window *win, Object *o, const char *value)
{
    SetGadgetAttrs((struct Gadget *)o, win, NULL, STRINGA_TextVal, (ULONG)value, TAG_DONE);
}

/**
 * @brief Show another program; an empty name gets that of the file.
 * @param win The dialog.
 * @param path Path of the program.
 */
static void set_program(struct Window *win, const char *path)
{
    static char exec[EXEC_SIZE];

    if (!deskfile_quote(path, exec, sizeof exec)) return;
    set_string(win, g_exec, exec);
    if (!*(const char *)ui_get(g_name, STRINGA_TextVal))
        set_string(win, g_name, (const char *)FilePart((STRPTR)path));
}

/**
 * @brief Let the user choose the program.
 * @param win The dialog.
 */
static void choose_program(struct Window *win)
{
    static char path[PATH_SIZE];

    if (choose(win, MSG_ASL_PROGRAM, FALSE, path)) set_program(win, path);
}

/**
 * @brief Let the user choose the icon.
 * @param win The dialog.
 */
static void choose_icon(struct Window *win)
{
    static char path[PATH_SIZE];

    if (choose(win, MSG_ASL_ICON, TRUE, path)) set_string(win, g_icon, path);
}

/**
 * @brief Take over the icons that were dropped on the dialog.
 * @param win The dialog.
 */
static void handle_drops(struct Window *win)
{
    const struct Gadget *row = (const struct Gadget *)icon_row;
    static Drop drop;

    while (drops_next(DROP_DIALOG, &drop)) {
        if (drop.y >= row->TopEdge && drop.y < row->TopEdge + row->Height) {
            if (drops_icon(&drop)) set_string(win, g_icon, drop.path);
            else DisplayBeep(win->WScreen);
        } else if (drop.kind == DROP_OTHER) {
            DisplayBeep(win->WScreen);
        } else {
            set_program(win, drop.path);
            /* only the Workbench knows the default tool */
            if (drop.kind == DROP_PROJECT)
                SetGadgetAttrs((struct Gadget *)g_launch, win, NULL,
                               CHOOSER_Selected, LAUNCH_WORKBENCH, TAG_DONE);
        }
        ActivateWindow(win);
    }
}

/**
 * @brief Make a string gadget with a button behind it.
 * @param string The string gadget.
 * @param id GA_ID of the button.
 * @param button Number of the button's text.
 * @return The group or NULL.
 */
static Object *with_button(Object *string, ULONG id, LONG button)
{
    return NewObject(LAYOUT_GetClass(), NULL,
        LAYOUT_Orientation, LAYOUT_ORIENT_HORIZ,
        LAYOUT_AddChild, (ULONG)string,
        LAYOUT_AddChild, (ULONG)ui_button(id, button),
        CHILD_WeightedWidth, 0,
        TAG_DONE);
}

/**
 * @brief Make the contents of the dialog.
 * @return The root group or NULL.
 */
static Object *build(void)
{
    const char *names[MAIN_COUNT];
    int i, selected = 0;

    for (i = 0; i < MAIN_COUNT; i++) {
        names[i] = S(MSG_CAT_FIRST + i);
        category_order[i] = i;
    }
    natural_order(names, category_order, MAIN_COUNT);
    for (i = 0; i < MAIN_COUNT; i++) {
        category_labels[i] = (STRPTR)names[category_order[i]];
        if (category_order[i] == now.category) selected = i;
    }
    for (i = 0; i < LAUNCH_COUNT; i++) launch_labels[i] = (STRPTR)S(MSG_LAUNCH_AUTO + i);
    g_name = ui_string(ID_NAME, now.name, NAME_SIZE);
    g_exec = ui_string(ID_EXEC, now.exec, EXEC_SIZE);
    g_icon = ui_string(ID_ICON, now.icon, PATH_SIZE);
    icon_row = with_button(g_icon, ID_PICTURE, MSG_CHOOSE_ICON);
    g_category = ui_chooser(ID_CATEGORY, category_labels, selected);
    g_launch = ui_chooser(ID_LAUNCH, launch_labels, now.launch);
    g_terminal = ui_checkbox(ID_TERMINAL, MSG_TERMINAL, now.terminal);
    g_show = ui_checkbox(ID_SHOW, MSG_SHOW, now.show);
    g_quick = ui_checkbox(ID_QUICK, MSG_QUICK, now.quick);

    return NewObject(LAYOUT_GetClass(), NULL, UI_ROOT_GROUP,
        LAYOUT_AddChild, (ULONG)NewObject(LAYOUT_GetClass(), NULL,
            LAYOUT_Orientation, LAYOUT_ORIENT_VERT,
            LAYOUT_BevelStyle, BVS_GROUP,
            LAYOUT_SpaceOuter, TRUE,
            LAYOUT_LeftSpacing, FRAME_SIDE, LAYOUT_RightSpacing, FRAME_SIDE,
            LAYOUT_TopSpacing, FRAME_TOPBOT, LAYOUT_BottomSpacing, FRAME_TOPBOT,
            LAYOUT_InnerSpacing, ROW_SPACING,
            LAYOUT_AddChild, (ULONG)g_name,
            CHILD_Label, (ULONG)ui_label(MSG_NAME),
            CHILD_WeightedHeight, 0,
            LAYOUT_AddChild, (ULONG)with_button(g_exec, ID_PROGRAM, MSG_CHOOSE_PROGRAM),
            CHILD_Label, (ULONG)ui_label(MSG_COMMAND),
            CHILD_WeightedHeight, 0,
            LAYOUT_AddChild, (ULONG)icon_row,
            CHILD_Label, (ULONG)ui_label(MSG_ICON),
            CHILD_WeightedHeight, 0,
            LAYOUT_AddChild, (ULONG)g_category,
            CHILD_Label, (ULONG)ui_label(MSG_CATEGORY),
            CHILD_WeightedHeight, 0,
            LAYOUT_AddChild, (ULONG)g_launch,
            CHILD_Label, (ULONG)ui_label(MSG_LAUNCH),
            CHILD_WeightedHeight, 0,
            LAYOUT_AddChild, (ULONG)g_terminal,
            CHILD_WeightedHeight, 0,
            LAYOUT_AddChild, (ULONG)g_show,
            CHILD_WeightedHeight, 0,
            LAYOUT_AddChild, (ULONG)g_quick,
            CHILD_WeightedHeight, 0,
            TAG_DONE),
        CHILD_WeightedHeight, 0,
        LAYOUT_AddChild, (ULONG)ui_filler(),
        LAYOUT_AddChild, (ULONG)NewObject(LAYOUT_GetClass(), NULL,
            LAYOUT_Orientation, LAYOUT_ORIENT_HORIZ,
            LAYOUT_AddChild, (ULONG)ui_button(ID_OK, MSG_OK),
            CHILD_WeightedWidth, 0,
            LAYOUT_AddChild, (ULONG)ui_filler(),
            LAYOUT_AddChild, (ULONG)ui_button(ID_CANCEL, MSG_CANCEL),
            CHILD_WeightedWidth, 0,
            TAG_DONE),
        CHILD_WeightedHeight, 0,
        TAG_DONE);
}

/**
 * @brief Handle the waiting events of the dialog.
 * @param window Its object.
 * @param root Its root group.
 * @param win Its window.
 * @param file See edit_entry().
 * @param[in,out] focus Whether the first gadget still has to be activated.
 * @return -1 to go on, else whether a file was written.
 */
static LONG handle(Object *window, Object *root, struct Window *win, char *file, BOOL *focus)
{
    ULONG result;
    UWORD code;

    while ((result = DoMethod(window, WM_HANDLEINPUT, (ULONG)&code)) != WMHI_LASTMSG) {
        ULONG id = 0;

        switch (result & WMHI_CLASSMASK) {
        case WMHI_CLOSEWINDOW:
            return FALSE;
        case WMHI_ACTIVE:
            /* ActivateWindow() works later: only now the gadget can get the cursor */
            if (*focus) ActivateLayoutGadget((struct Gadget *)root, win, NULL, (ULONG)g_name);
            *focus = FALSE;
            break;
        case WMHI_VANILLAKEY:
            if ((result & WMHI_KEYMASK) == KEY_ESC) return FALSE;
            if ((result & WMHI_KEYMASK) == KEY_RETURN) id = ID_OK;
            break;
        case WMHI_GADGETUP:
            id = result & WMHI_GADGETMASK;
            break;
        }
        switch (id) {
        case ID_PROGRAM: choose_program(win); break;
        case ID_PICTURE: choose_icon(win); break;
        case ID_OK: if (store(win, file)) return TRUE; break;
        case ID_CANCEL: return FALSE;
        }
    }
    return -1;
}

/**
 * @brief Open the dialog and wait until it is closed.
 * @param parent See edit_entry().
 * @param parent_win See edit_entry().
 * @param file See edit_entry().
 * @return Whether a file was written.
 */
static BOOL run(Object *parent, struct Window *parent_win, char *file)
{
    Object *root = build(), *window;
    struct Window *win;
    BOOL focus = TRUE;
    LONG result = FALSE;
    UWORD code;

    if (!root) return FALSE;
    window = NewObject(WINDOW_GetClass(), NULL,
        WA_Title,           (ULONG)S(*file ? MSG_TITLE_EDIT : MSG_TITLE_NEW),
        WA_Activate,        TRUE,
        WA_DepthGadget,     TRUE,
        WA_DragBar,         TRUE,
        WA_CloseGadget,     TRUE,
        WA_SizeGadget,      TRUE,
        WA_IDCMP,           IDCMP_VANILLAKEY | IDCMP_ACTIVEWINDOW,
        WINDOW_RefWindow,   (ULONG)parent_win,
        WINDOW_Position,    WPOS_CENTERWINDOW,
        WINDOW_ParentGroup, (ULONG)root,
        TAG_DONE);
    if (!window) {
        DisposeObject(root);
        return FALSE;
    }
    if ((win = (struct Window *)DoMethod(window, WM_OPEN))) {
        ULONG sig = ui_get(window, WINDOW_SigMask), psig = ui_get(parent, WINDOW_SigMask);
        struct AppWindow *app = drops_add(win, DROP_DIALOG);
        static Drop drop;

        do {
            ULONG got = Wait(sig | psig | drops_signal() | SIGBREAKF_CTRL_C | SIGBREAKF_CTRL_F);

            if (got & SIGBREAKF_CTRL_C) {
                Signal(FindTask(NULL), SIGBREAKF_CTRL_C);   /* for the main window */
                break;
            }
            if (got & SIGBREAKF_CTRL_F) {
                WindowToFront(win);
                ActivateWindow(win);
            }
            handle_drops(win);
            /* the busy main window only has to be redrawn */
            while (DoMethod(parent, WM_HANDLEINPUT, (ULONG)&code) != WMHI_LASTMSG) ;
            result = handle(window, root, win, file, &focus);
        } while (result < 0);
        drops_remove(app);
        while (drops_next(DROP_DIALOG, &drop)) ;    /* too late */
    } else {
        ui_ask(parent_win, MSG_ERR_WINDOW, MSG_REQ_OK, NULL, NULL);
    }
    DisposeObject(window);
    return result > 0;
}

/**
 * @brief Fill in the values of a new entry.
 * @param drop The dropped file.
 */
static void use_drop(const Drop *drop)
{
    strncpy(now.name, (const char *)FilePart((STRPTR)drop->path), sizeof now.name - 1);
    now.name[sizeof now.name - 1] = 0;
    if (!deskfile_quote(drop->path, now.exec, sizeof now.exec)) now.exec[0] = 0;
    if (drop->kind == DROP_PROJECT) now.launch = LAUNCH_WORKBENCH;
}

BOOL edit_entry(Object *parent, struct Window *win, const char *const *langs, int nlangs,
                char *file, const Drop *drop)
{
    char *buffers = AllocVec(2 * (DESKIO_MAX + 1), MEMF_ANY);
    LONG error = 0;
    BOOL written = FALSE;

    if (!buffers) {
        ui_dos_error(win, file, ERROR_NO_FREE_STORE);
        return FALSE;
    }
    text = buffers;
    spare = buffers + DESKIO_MAX + 1;
    *text = 0;
    if (*file) error = deskio_load(file, text);
    if (error) {
        ui_dos_error(win, file, error);
    } else {
        read_fields(langs, nlangs);
        now = before;
        if (drop) use_drop(drop);
        SetAttrs(parent, WA_BusyPointer, TRUE, TAG_DONE);
        written = run(parent, win, file);
        SetAttrs(parent, WA_BusyPointer, FALSE, TAG_DONE);
    }
    FreeVec(buffers);
    return written;
}
