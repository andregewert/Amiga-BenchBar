/**
 * @file talk.c
 * @brief Talks to the notification server Herald through its ARexx port.
 */
#include <exec/types.h>
#include <exec/ports.h>
#include <dos/dos.h>
#include <rexx/errors.h>
#include <rexx/rxslib.h>
#include <rexx/storage.h>

#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/rexxsyslib.h>

#include <string.h>

#include "bubble.h"
#include "talk.h"

#define HERALD_PORT "HERALD"                /**< ARexx port of Herald */
#define QUERY       "HERALD_QUERY UNREAD"   /**< asks for the number of unread messages */
#define PATIENCE    10      /**< looks until an answer is given up */
#define CLOSE_TRIES 50      /**< times 1/25 s to wait for answers at the end */

struct RxsLib *RexxSysBase = NULL;  /**< rexxsyslib.library, opened with the first command */

static struct MsgPort *replies;     /**< the answers */
static int waiting;                 /**< commands that are not answered yet */
static int asked;                   /**< looks for which the answer may still take, 0: none is expected */
static LONG unread = BUBBLE_OFF;    /**< see talk_unread() */

/**
 * @brief Send a command to Herald.
 * @param command The command.
 * @return FALSE if Herald is not running or there is no memory.
 */
static BOOL send(const char *command)
{
    struct MsgPort *herald;
    struct RexxMsg *msg;

    if (!replies && !(replies = CreateMsgPort())) return FALSE;
    if (!RexxSysBase && !(RexxSysBase = (struct RxsLib *)OpenLibrary((STRPTR)RXSNAME, 36))) return FALSE;
    if (!(msg = CreateRexxMsg(replies, NULL, NULL))) return FALSE;
    /* without a host CreateRexxMsg() leaves the name empty, and Herald refuses the message */
    msg->rm_Node.mn_Node.ln_Name = (char *)"REXX";
    if (!(msg->rm_Args[0] = (STRPTR)CreateArgstring((STRPTR)command, strlen(command)))) {
        DeleteRexxMsg(msg);
        return FALSE;
    }
    msg->rm_Action = RXCOMM | RXFF_RESULT;
    Forbid();
    if ((herald = FindPort((STRPTR)HERALD_PORT))) PutMsg(herald, (struct Message *)msg);
    Permit();
    if (herald) {
        waiting++;
        return TRUE;
    }
    DeleteArgstring(msg->rm_Args[0]);
    DeleteRexxMsg(msg);
    return FALSE;
}

/**
 * @brief Test whether Herald is running.
 * @return TRUE if its port is there.
 */
static BOOL running(void)
{
    BOOL there;

    Forbid();
    there = FindPort((STRPTR)HERALD_PORT) != NULL;
    Permit();
    return there;
}

void talk_ask(void)
{
    if (!running()) {
        unread = BUBBLE_OFF;
        asked = 0;
        return;
    }
    if (unread == BUBBLE_OFF) unread = 0;
    if (asked && --asked) return;
    if (send(QUERY)) asked = PATIENCE;
}

LONG talk_unread(void)
{
    return unread;
}

void talk_center(BOOL toggle)
{
    send(toggle ? "HERALD_CENTER TOGGLE" : "HERALD_CENTER SHOW");
}

ULONG talk_signal(void)
{
    return replies ? 1UL << replies->mp_SigBit : 0;
}

BOOL talk_answers(void)
{
    struct RexxMsg *msg;
    LONG old = unread;

    while (replies && (msg = (struct RexxMsg *)GetMsg(replies))) {
        /* the result is a string only then, and belongs to us */
        char *result = msg->rm_Result1 == RC_OK ? (char *)msg->rm_Result2 : NULL;

        if (!strcmp((const char *)msg->rm_Args[0], QUERY)) {
            unread = bubble_number(result);
            asked = 0;
        }
        if (result) DeleteArgstring((UBYTE *)result);
        DeleteArgstring(msg->rm_Args[0]);
        DeleteRexxMsg(msg);
        waiting--;
    }
    return unread != old;
}

void talk_close(void)
{
    int i;

    talk_answers();
    for (i = 0; waiting && i < CLOSE_TRIES; i++) {
        Delay(2);
        talk_answers();
    }
    if (waiting) {
        /* an answer may still come: its port has to stay, but nobody can be signalled any more */
        replies->mp_Flags = PA_IGNORE;
        return;
    }
    if (replies) DeleteMsgPort(replies);
    if (RexxSysBase) CloseLibrary((struct Library *)RexxSysBase);
    replies = NULL;
    RexxSysBase = NULL;
}
