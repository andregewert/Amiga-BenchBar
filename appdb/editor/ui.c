/**
 * @file ui.c
 * @brief Classes, gadgets and requesters for both windows of the editor.
 */
#include <exec/types.h>
#include <dos/dos.h>
#include <intuition/intuition.h>
#include <intuition/gadgetclass.h>
#include <gadgets/button.h>
#include <gadgets/checkbox.h>
#include <gadgets/chooser.h>
#include <gadgets/layout.h>
#include <gadgets/string.h>
#include <images/label.h>

#include <proto/button.h>
#include <proto/checkbox.h>
#include <proto/chooser.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/label.h>
#include <proto/layout.h>
#include <proto/string.h>

#include "deskfile.h"
#include "locale.h"
#include "natsort.h"
#include "ui.h"

struct IntuitionBase *IntuitionBase = NULL; /**< intuition.library */
struct Library *AslBase = NULL;             /**< asl.library */
struct Library *WindowBase = NULL;          /**< window.class */
struct Library *LayoutBase = NULL;          /**< layout.gadget */
struct Library *ButtonBase = NULL;          /**< button.gadget */
struct Library *CheckBoxBase = NULL;        /**< checkbox.gadget */
struct Library *ChooserBase = NULL;         /**< chooser.gadget */
struct Library *ListBrowserBase = NULL;     /**< listbrowser.gadget */
struct Library *StringBase = NULL;          /**< string.gadget */
struct Library *LabelBase = NULL;           /**< label.image */

/** What is opened besides intuition.library. */
static const struct {
    struct Library **base;  /**< where its base is */
    const char *name;       /**< its name */
    ULONG version;          /**< lowest version */
} classes[] = {
    { &AslBase,         "asl.library", 39 },
    { &WindowBase,      "window.class", 44 },
    { &LayoutBase,      "gadgets/layout.gadget", 44 },
    { &ButtonBase,      "gadgets/button.gadget", 44 },
    { &CheckBoxBase,    "gadgets/checkbox.gadget", 44 },
    { &ChooserBase,     "gadgets/chooser.gadget", 45 },     /* CHOOSER_LabelArray */
    { &ListBrowserBase, "gadgets/listbrowser.gadget", 44 },
    { &StringBase,      "gadgets/string.gadget", 44 },
    { &LabelBase,       "images/label.image", 44 }
};
#define CLASS_COUNT (sizeof classes / sizeof *classes)  /**< their number */

BOOL ui_open(void)
{
    ULONG i;

    if (!(IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 39)))
        return FALSE;
    for (i = 0; i < CLASS_COUNT; i++) {
        if (!(*classes[i].base = OpenLibrary((STRPTR)classes[i].name, classes[i].version))) {
            ui_ask(NULL, MSG_ERR_CLASS, MSG_REQ_OK, classes[i].name, NULL);
            return FALSE;
        }
    }
    return TRUE;
}

void ui_close(void)
{
    ULONG i;

    for (i = 0; i < CLASS_COUNT; i++) {
        if (*classes[i].base) CloseLibrary(*classes[i].base);
    }
    if (IntuitionBase) CloseLibrary((struct Library *)IntuitionBase);
}

LONG ui_ask(struct Window *win, LONG text, LONG gadgets, const char *a, const char *b)
{
    struct EasyStruct es = { sizeof es, 0, (STRPTR)APPNAME, NULL, NULL };
    const char *args[2];

    args[0] = a;
    args[1] = b;
    es.es_TextFormat = (STRPTR)S(text);
    es.es_GadgetFormat = (STRPTR)S(gadgets);
    return EasyRequestArgs(win, &es, NULL, (APTR)args);
}

void ui_dos_error(struct Window *win, const char *file, LONG error)
{
    char reason[84];

    reason[0] = 0;
    Fault(error, NULL, (STRPTR)reason, sizeof reason);
    ui_ask(win, MSG_ERR_FILE, MSG_REQ_OK, file, reason);
}

ULONG ui_get(Object *o, ULONG attr)
{
    ULONG value = 0;

    GetAttr(attr, o, &value);
    return value;
}

void ui_categories(int *order)
{
    const char *names[MAIN_COUNT];
    int i;

    for (i = 0; i < MAIN_COUNT; i++) {
        names[i] = S(MSG_CAT_FIRST + i);
        order[i] = i;
    }
    natural_order(names, order, MAIN_COUNT);
}

Object *ui_button(ULONG id, LONG text)
{
    return NewObject(BUTTON_GetClass(), NULL,
        GA_ID, id,
        GA_RelVerify, TRUE,
        GA_TabCycle, TRUE,
        GA_Text, (ULONG)S(text),
        BUTTON_TextPadding, TRUE,
        TAG_DONE);
}

Object *ui_checkbox(ULONG id, LONG text, BOOL on)
{
    return NewObject(CHECKBOX_GetClass(), NULL,
        GA_ID, id,
        GA_RelVerify, TRUE,
        GA_TabCycle, TRUE,
        GA_Text, (ULONG)S(text),
        CHECKBOX_Checked, on,
        TAG_DONE);
}

Object *ui_string(ULONG id, const char *text, LONG size)
{
    return NewObject(STRING_GetClass(), NULL,
        GA_ID, id,
        GA_RelVerify, TRUE,
        GA_TabCycle, TRUE,
        STRINGA_TextVal, (ULONG)text,
        STRINGA_MaxChars, size,
        STRINGA_MinVisible, 24,
        TAG_DONE);
}

Object *ui_chooser(ULONG id, STRPTR *labels, LONG selected)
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

Object *ui_label(LONG text)
{
    return NewObject(LABEL_GetClass(), NULL, LABEL_Text, (ULONG)S(text), TAG_DONE);
}

Object *ui_filler(void)
{
    return NewObject(LAYOUT_GetClass(), NULL, TAG_DONE);
}
