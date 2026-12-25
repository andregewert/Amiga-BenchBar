/**
 * @file wbnotify.c
 * @brief Notifications about the Workbench screen closing and opening.
 */
#include <exec/types.h>
#include <exec/ports.h>
#include <inline/macros.h>

#include <proto/dos.h>
#include <proto/exec.h>

#include "wbnotify.h"

#define SN_WORKBENCH 3  /**< WbMessage.type of Workbench notifications */

/** Message of screennotify.library. */
struct WbMessage {
    struct Message msg;     /**< for exec */
    ULONG type;             /**< kind of the notification */
    ULONG value;            /**< Workbench: 0 = closing, 1 = open */
};

/** AddWorkbenchClient(port, priority)(a0, d0): returns a handle or NULL. */
#define AddWorkbenchClient(port, pri) \
    LP2(0x36, APTR, AddWorkbenchClient, struct MsgPort *, port, a0, LONG, pri, d0, \
    , notify_base)

/** RemWorkbenchClient(handle)(a0): returns FALSE while the library is busy. */
#define RemWorkbenchClient(handle) \
    LP1(0x3c, BOOL, RemWorkbenchClient, APTR, handle, a0, , notify_base)

static struct Library *notify_base;     /**< screennotify.library or NULL */
static struct MsgPort *notify_port;     /**< receives the notifications */
static APTR client;                     /**< our registration */
static struct WbMessage *current;   /**< message taken, not replied yet */

BOOL wbnotify_init(void)
{
    if (!(notify_base = OpenLibrary((STRPTR)"screennotify.library", 1))) return FALSE;
    if ((notify_port = CreateMsgPort())) client = AddWorkbenchClient(notify_port, 0);
    if (!client) wbnotify_exit();
    return client != NULL;
}

void wbnotify_exit(void)
{
    wbnotify_reply();
    if (client) {
        while (!RemWorkbenchClient(client)) Delay(10);
        client = NULL;
    }
    if (notify_port) DeleteMsgPort(notify_port);
    notify_port = NULL;
    if (notify_base) CloseLibrary(notify_base);
    notify_base = NULL;
}

ULONG wbnotify_signal(void)
{
    return notify_port ? 1UL << notify_port->mp_SigBit : 0;
}

WbEvent wbnotify_get(void)
{
    if (!notify_port || !(current = (struct WbMessage *)GetMsg(notify_port))) return WBN_NONE;
    if (current->type != SN_WORKBENCH) return WBN_OTHER;
    return current->value ? WBN_OPEN : WBN_CLOSE;
}

void wbnotify_reply(void)
{
    if (current) ReplyMsg(&current->msg);
    current = NULL;
}
