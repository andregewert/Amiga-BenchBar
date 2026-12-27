/**
 * @file system.c
 * @brief Commands of the start menu for the whole system: run, restart.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/ports.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <rexx/errors.h>
#include <rexx/storage.h>

#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/rexxsyslib.h>

#include "system.h"

#define WB_PORT     "WORKBENCH"                         /**< ARexx port of the Workbench */
/** Opens the window; why ROOT is necessary: see system_execute(). */
#define WB_EXECUTE  "MENU WINDOW ROOT INVOKE WORKBENCH.EXECUTE"
#define MAX_VOLUMES 64      /**< most volumes whose buffers are written */
#define DISK_TICKS  100     /**< time for the drives to finish (1/50 s) */

struct RxsLib *RexxSysBase = NULL;  /**< rexxsyslib.library, opened when needed */

static struct MsgPort *replies;     /**< takes the replies without a signal, or NULL */
static int waiting;                 /**< messages that were not replied yet */

BOOL system_rexx(void)
{
    if (!RexxSysBase)
        RexxSysBase = (struct RxsLib *)OpenLibrary((STRPTR)"rexxsyslib.library", 36);
    return RexxSysBase != NULL;
}

BOOL system_command(const char *command)
{
    BPTR in = Open((STRPTR)"NIL:", MODE_OLDFILE);

    if (!in) return FALSE;
    /* asynchronous: the Shell closes the input */
    if (SystemTags((STRPTR)command, SYS_Input, (ULONG)in, SYS_Output, 0, SYS_Asynch, TRUE,
                   SYS_UserShell, TRUE, TAG_DONE) != -1)
        return TRUE;
    Close(in);
    return FALSE;
}

/**
 * @brief Open the library and make the port for the replies.
 *
 * The port has its own memory, as it may have to outlive the program.
 *
 * @return FALSE if that failed.
 */
static BOOL prepare(void)
{
    if (!system_rexx()) return FALSE;
    if (!replies && (replies = AllocVec(sizeof *replies, MEMF_PUBLIC | MEMF_CLEAR))) {
        struct List *l = &replies->mp_MsgList;

        replies->mp_Node.ln_Type = NT_MSGPORT;
        replies->mp_Flags = PA_IGNORE;
        l->lh_Head = (struct Node *)&l->lh_Tail;
        l->lh_TailPred = (struct Node *)&l->lh_Head;
    }
    return replies != NULL;
}

BOOL system_execute(void)
{
    struct RexxMsg *msg;
    struct MsgPort *wb;

    if (!prepare()) return FALSE;
    if (!(msg = CreateRexxMsg(replies, NULL, NULL))) return FALSE;
    if (!(msg->rm_Args[0] = CreateArgstring((STRPTR)WB_EXECUTE, sizeof WB_EXECUTE - 1))) {
        DeleteRexxMsg(msg);
        return FALSE;
    }
    msg->rm_Action = RXCOMM;
    Forbid();
    if ((wb = FindPort((STRPTR)WB_PORT))) PutMsg(wb, (struct Message *)msg);
    Permit();
    if (wb) {
        waiting++;
        return TRUE;
    }
    DeleteArgstring(msg->rm_Args[0]);
    DeleteRexxMsg(msg);
    return FALSE;
}

BOOL system_poll(void)
{
    struct RexxMsg *msg;
    BOOL ok = TRUE;

    while (waiting && (msg = (struct RexxMsg *)GetMsg(replies))) {
        if (msg->rm_Result1 >= RC_ERROR) ok = FALSE;
        DeleteArgstring(msg->rm_Args[0]);
        DeleteRexxMsg(msg);
        waiting--;
    }
    return ok;
}

void system_exit(void)
{
    system_poll();
    if (waiting) return;
    if (replies) FreeVec(replies);
    if (RexxSysBase) CloseLibrary((struct Library *)RexxSysBase);
    replies = NULL;
    RexxSysBase = NULL;
}

void system_restart(void)
{
    struct MsgPort *volume[MAX_VOLUMES];
    struct DosList *dl;
    int n = 0, i;

    /* first collect the ports: no packets while the list is locked */
    dl = LockDosList(LDF_VOLUMES | LDF_READ);
    while (n < MAX_VOLUMES && (dl = NextDosEntry(dl, LDF_VOLUMES))) {
        if (dl->dol_Task) volume[n++] = dl->dol_Task;
    }
    UnLockDosList(LDF_VOLUMES | LDF_READ);
    for (i = 0; i < n; i++) DoPkt0(volume[i], ACTION_FLUSH);
    Delay(DISK_TICKS);
    ColdReboot();
}

ULONG system_milliseconds(void)
{
    ULONG seconds, micros;

    CurrentTime(&seconds, &micros);
    return seconds * 1000 + micros / 1000;
}
