/**
 * @file server.c
 * @brief The port through which other programs show symbols beside the clock
 *        and report windows that need attention.
 *
 * UtilityBase must not be defined here: multiplications and divisions of the
 * C library for the 68000 use it, too, so its startup code has to open it
 * before main() and to close it after everything else.
 */
#include <exec/execbase.h>
#include <exec/memory.h>
#include <exec/ports.h>

#include <proto/exec.h>
#include <proto/utility.h>

#include <string.h>

#include "benchbar.h"
#include "icons.h"
#include "server.h"
#include "system.h"

/** The sizes in tray.h, which has no Amiga headers, have to be those of the interface. */
typedef char sizes_match[BAR_SYMBOL_SIZE == MOTIF_SIZE && BAR_SIZE_MAX == SYMBOL_MAX &&
                         BAR_MENU_MAX == SYMBOL_ITEMS &&
                         BAR_NAME_SIZE == sizeof ((Symbol *)0)->name &&
                         BAR_NAME_SIZE == APPLET_NAME_SIZE &&
                         BAR_HINT_SIZE == sizeof ((Symbol *)0)->hint &&
                         BAR_LABEL_SIZE == sizeof ((SymbolItem *)0)->label ? 1 : -1];

static struct MsgPort *port;            /**< the port or NULL */
static LONG (*report_window)(const void *window, BOOL on);  /**< see server_open() */
static Tray tray;                       /**< the symbols */
static int symbol_size = BAR_SYMBOL_SIZE;       /**< size in which symbols are shown */
static ULONG last_number;               /**< number of the newest symbol */
static ULONG removed[8];                /**< symbols removed by the user last, 0: none */
static int next_removed;                /**< place for the next one */

/**
 * @brief Test whether a task is in a list of exec.
 * @param list The list.
 * @param task The task, only compared.
 * @return TRUE if it is.
 */
static BOOL listed(const struct List *list, const void *task)
{
    const struct Node *n;

    for (n = list->lh_Head; n->ln_Succ; n = n->ln_Succ) {
        if (n == task) return TRUE;
    }
    return FALSE;
}

/**
 * @brief Test whether a task still exists.
 *
 * To be called under Forbid(), so that it cannot end right afterwards. The
 * lists are also changed by interrupts, hence Disable().
 *
 * @param task The task.
 * @return TRUE if it does.
 */
static BOOL alive(const void *task)
{
    BOOL found;

    Disable();
    found = listed(&SysBase->TaskReady, task) || listed(&SysBase->TaskWait, task);
    Enable();
    return found;
}

/**
 * @brief Give the program its waiting message back.
 * @param s The symbol, with such a message.
 * @param e The event to report.
 */
static void answer(Symbol *s, const SymbolEvent *e)
{
    struct BarMessage *m = s->waiting;

    s->waiting = NULL;
    Forbid();
    if (alive(s->client)) {
        m->result = BAR_OK;
        m->event.type = e->type;
        m->event.value = e->value;
        m->event.left = e->box.x;
        m->event.top = e->box.y;
        m->event.width = e->box.w;
        m->event.height = e->box.h;
        ReplyMsg(&m->msg);
    }
    Permit();
}

/**
 * @brief Report an event now, or keep it until the program asks.
 * @param s The symbol.
 * @param e The event.
 */
static void report(Symbol *s, const SymbolEvent *e)
{
    if (s->waiting) answer(s, e);
    else symbol_push(s, e);
}

/**
 * @brief Report the size of the symbols.
 *
 * Only the last one counts, so it replaces one that is still kept.
 *
 * @param s The symbol of a program.
 */
static void report_size(Symbol *s)
{
    SymbolEvent e = { BAR_EV_SIZE, 0, { 0, 0, 0, 0 } };
    int i;

    e.value = symbol_size;
    for (i = 0; i < s->event_count; i++) {
        if (s->event[i].type != BAR_EV_SIZE) continue;
        s->event[i] = e;
        return;
    }
    report(s, &e);
}

/**
 * @brief Remove a symbol and tell its program.
 * @param i Its place.
 * @param reason enum BarGone.
 */
static void drop(int i, int reason)
{
    Symbol *s = tray_remove(&tray, i);
    SymbolEvent e = { BAR_EV_GONE, 0, { 0, 0, 0, 0 } };

    e.value = reason;
    if (s->waiting) answer(s, &e);
    FreeVec(s);
}

/**
 * @brief Test whether the user has removed a symbol.
 *
 * A program that was busy at that time only asks later.
 *
 * @param number Its number.
 * @return TRUE if it is one of the last ones.
 */
static BOOL was_removed(ULONG number)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (number && removed[i] == number) return TRUE;
    }
    return FALSE;
}

/**
 * @brief Copy a text and cut it off if necessary.
 * @param[out] dst The copy.
 * @param src The text or NULL.
 * @param size Size of the copy.
 */
static void copy_text(char *dst, const char *src, ULONG size)
{
    if (src) while (--size && *src) *dst++ = *src++;
    *dst = 0;
}

/**
 * @brief Set attributes of a symbol.
 * @param s The symbol.
 * @param tags The attributes or NULL.
 * @return TRUE if the picture may have changed. A new hint alone needs no
 *         drawing; some programs change it every second.
 */
static BOOL set_symbol(Symbol *s, const struct TagItem *tags)
{
    struct TagItem *state = (struct TagItem *)tags, *tag;
    ULONG size = GetTagData(BAR_Size, BAR_SYMBOL_SIZE, tags);
    BOOL drawn = FALSE;

    while ((tag = NextTagItem(&state))) {
        const void *data = (const void *)tag->ti_Data;

        if (tag->ti_Tag == BAR_Pixels && data) {
            ULONG bytes = size * size * sizeof *s->pixels;

            if (size != 16 && size != 24 && size != 32) continue;
            if (!s->has_pixels || s->size != (int)size || memcmp(s->pixels, data, bytes)) drawn = TRUE;
            memcpy(s->pixels, data, bytes);
            s->has_pixels = 1;
            s->size = size;
            s->file[0] = 0;
            s->load = 0;
        } else if (tag->ti_Tag == BAR_ImageFile && data) {
            copy_text(s->file, data, sizeof s->file);
            s->load = 1;
            drawn = TRUE;
        } else if (tag->ti_Tag == BAR_Hint) {
            copy_text(s->hint, data, sizeof s->hint);
        } else if (tag->ti_Tag == BAR_ClickMenu) {
            s->click_menu = tag->ti_Data != 0;
        } else if (tag->ti_Tag == BAR_Menu) {
            const struct BarMenuItem *item = data;

            s->item_count = 0;
            for (; item && item->label && s->item_count < SYMBOL_ITEMS; item++) {
                SymbolItem *to = &s->item[s->item_count++];

                to->id = item->id;
                to->disabled = (item->flags & BAR_ITEM_DISABLED) != 0;
                to->line = (item->flags & BAR_ITEM_LINE) && s->item_count > 1;
                copy_text(to->label, item->label, sizeof to->label);
            }
        }
    }
    return drawn;
}

/**
 * @brief Make a new symbol.
 * @param name Its name.
 * @param client Its task, NULL for a script.
 * @param tags Its attributes or NULL.
 * @param[out] number Its number.
 * @return enum BarResult.
 */
static LONG open_symbol(const char *name, const void *client, const struct TagItem *tags,
                        ULONG *number)
{
    Symbol *s;
    int place;

    if (!name || !*name || strlen(name) >= BAR_NAME_SIZE) return BAR_BADARGS;
    /* a program that was started again must not find its old symbol */
    server_check();
    if (!(s = AllocVec(sizeof *s, MEMF_CLEAR))) return BAR_NOMEM;
    strcpy(s->name, name);
    s->client = client;
    if ((place = tray_add(&tray, s)) < 0) {
        FreeVec(s);
        return place == TRAY_FULL ? BAR_FULL : BAR_EXISTS;
    }
    set_symbol(s, tags);
    *number = s->number = ++last_number;
    return BAR_OK;
}

/**
 * @brief Carry out a message and reply to it, except if it has to wait.
 * @param m The message.
 * @return TRUE if the symbols have changed.
 */
static BOOL handle(struct BarMessage *m)
{
    BOOL changed = FALSE;
    LONG result = BAR_OK;
    SymbolEvent e;
    Symbol *s = NULL;
    int i = -1;

    if (m->version != BAR_PROTOCOL) {
        result = BAR_VERSION;
    } else if (!m->task) {
        result = BAR_BADARGS;       /* no task means a script, see rexx.h */
    } else if (m->command == BAR_CMD_OPEN) {
        result = open_symbol(m->name, m->task, m->tags, &m->symbol);
        changed = TRUE;
    } else if (m->command == BAR_CMD_ATTENTION) {
        result = report_window(m->window, m->on != 0);
    } else if (m->command == BAR_CMD_SIZE) {
        m->event.value = symbol_size;
    } else if (m->command < BAR_CMD_OPEN || m->command > BAR_CMD_CLOSE) {
        result = BAR_UNKNOWN;
    } else {
        i = tray_find(&tray, m->symbol);
        if (i >= 0) s = tray.symbol[i];
        if (!s && m->command == BAR_CMD_WAIT && was_removed(m->symbol)) {
            memset(&m->event, 0, sizeof m->event);
            m->event.type = BAR_EV_GONE;
            m->event.value = BAR_GONE_REMOVED;
        } else if (!s || s->client != m->task) {
            result = BAR_NOTFOUND;
        } else if (m->command == BAR_CMD_SET) {
            changed = set_symbol(s, m->tags);
        } else if (m->command == BAR_CMD_CLOSE) {
            drop(i, BAR_GONE_CLOSED);
            changed = TRUE;
        } else if (s->waiting) {
            result = BAR_BADARGS;
        } else {
            s->waiting = m;
            if (symbol_pop(s, &e)) answer(s, &e);
            return FALSE;
        }
    }
    m->result = result;
    ReplyMsg(&m->msg);
    return changed;
}

void server_open(LONG (*attention)(const void *window, BOOL on))
{
    report_window = attention;
    if (!(port = CreateMsgPort())) return;
    /* a program must not take a symbol of this bar for that of the last one */
    last_number = system_milliseconds();
    port->mp_Node.ln_Name = (char *)BAR_PORT;
    port->mp_Node.ln_Pri = 0;
    AddPort(port);
}

void server_close(void)
{
    struct BarMessage *m;

    if (!port) return;
    /* first the port, so that nobody tries again before the end */
    RemPort(port);
    while ((m = (struct BarMessage *)GetMsg(port))) {
        m->result = BAR_NOTRUNNING;
        ReplyMsg(&m->msg);
    }
    while (tray.count > 0) drop(0, BAR_GONE_QUIT);
    DeleteMsgPort(port);
    port = NULL;
}

ULONG server_signal(void)
{
    return port ? 1UL << port->mp_SigBit : 0;
}

BOOL server_events(void)
{
    struct BarMessage *m;
    BOOL changed = FALSE;

    while (port && (m = (struct BarMessage *)GetMsg(port))) {
        if (handle(m)) changed = TRUE;
    }
    return changed;
}

BOOL server_check(void)
{
    BOOL changed = FALSE;
    int i;

    for (i = tray.count - 1; i >= 0; i--) {
        BOOL here;

        if (!tray.symbol[i]->client) continue;      /* of a script */
        Forbid();
        here = alive(tray.symbol[i]->client);
        Permit();
        if (here) continue;
        drop(i, BAR_GONE_CLOSED);
        changed = TRUE;
    }
    return changed;
}

const Tray *server_tray(void)
{
    return &tray;
}

void server_order(const AppletList *order)
{
    tray_order(&tray, order);
}

BOOL server_click(int i, const Box *box)
{
    SymbolEvent e = { BAR_EV_CLICK, 0, { 0, 0, 0, 0 } };
    Symbol *s = tray.symbol[i];

    if (!s->client) return !*s->command || system_command(s->command);
    e.box = *box;
    report(s, &e);
    return TRUE;
}

void server_menu(ULONG number, ULONG id)
{
    SymbolEvent e = { BAR_EV_MENU, 0, { 0, 0, 0, 0 } };
    int i = tray_find(&tray, number);

    e.value = id;
    if (i >= 0) report(tray.symbol[i], &e);
}

void server_remove(int i)
{
    removed[next_removed] = tray.symbol[i]->number;
    next_removed = (next_removed + 1) % 8;
    drop(i, BAR_GONE_REMOVED);
}

LONG server_script_set(const char *name, const char *image, const char *hint, const char *command)
{
    struct TagItem tags[3];
    ULONG number;
    LONG result;
    int i;

    /* half a path or command is worse than none */
    if ((image && strlen(image) >= sizeof ((Symbol *)0)->file) ||
        (command && strlen(command) >= sizeof ((Symbol *)0)->command)) return BAR_BADARGS;
    tags[0].ti_Tag = image ? BAR_ImageFile : TAG_IGNORE;
    tags[0].ti_Data = (ULONG)image;
    tags[1].ti_Tag = hint ? BAR_Hint : TAG_IGNORE;
    tags[1].ti_Data = (ULONG)hint;
    tags[2].ti_Tag = TAG_DONE;

    i = tray_named(&tray, name);
    if (i >= 0 && !tray.symbol[i]->client) {
        set_symbol(tray.symbol[i], tags);
    } else {
        /* also reports the symbol of a program that is still running */
        if ((result = open_symbol(name, NULL, tags, &number)) != BAR_OK) return result;
        i = tray_find(&tray, number);
    }
    if (command) strcpy(tray.symbol[i]->command, command);
    return BAR_OK;
}

LONG server_script_remove(const char *name)
{
    int i = tray_named(&tray, name);

    if (i < 0) return BAR_NOTFOUND;
    if (tray.symbol[i]->client) return BAR_EXISTS;
    drop(i, BAR_GONE_CLOSED);
    return BAR_OK;
}

void server_size(int size)
{
    int i;

    if (size == symbol_size) return;
    symbol_size = size;
    server_reload();
    for (i = 0; i < tray.count; i++) {
        if (tray.symbol[i]->client) report_size(tray.symbol[i]);
    }
}

void server_reload(void)
{
    int i;

    for (i = 0; i < tray.count; i++) tray.symbol[i]->load = tray.symbol[i]->file[0] != 0;
}

BOOL server_waiting(void)
{
    int i;

    for (i = 0; i < tray.count; i++) {
        if (tray.symbol[i]->load) return TRUE;
    }
    return FALSE;
}

void server_load(void)
{
    int i;

    for (i = 0; i < tray.count; i++) {
        Symbol *s = tray.symbol[i];

        if (!s->load) continue;
        s->load = 0;
        s->has_pixels = icons_read(s->file, s->pixels, symbol_size);
        s->size = symbol_size;
        return;
    }
}
