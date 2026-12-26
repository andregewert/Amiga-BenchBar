/**
 * @file cpuload.c
 * @brief How busy the CPU is, by samples at irregular times.
 */
#include <exec/execbase.h>
#include <exec/interrupts.h>
#include <exec/ports.h>
#include <devices/timer.h>

#include <proto/exec.h>

#include "cpuload.h"

#define SHORTEST 12000      /**< shortest time between two samples (microseconds) */
#define FEWEST   25         /**< fewest samples for a result, half a second */
#define SPREAD   0x3FFF     /**< it is longer by up to this, a mask: 20 ms on average */

static struct MsgPort port;         /**< replies of the timer, cause the interrupt */
static struct Interrupt interrupt;  /**< the software interrupt */
static struct timerequest *timer;   /**< the request, NULL if the device is not open */
static struct Task *owner;          /**< task that waits for the end */
static BYTE end_bit = -1;           /**< its signal */
static volatile BOOL running;       /**< whether there are samples */
static volatile BOOL ending;        /**< whether the interrupt shall not start the timer again */
static volatile ULONG busy;         /**< samples with a running task */
static volatile ULONG total;        /**< all samples */
static UWORD noise = 0xACE1;        /**< the last pseudo random number, never 0 */

/**
 * @brief Take a sample and start the timer again.
 *
 * Runs as a software interrupt. No multiplication or division here: they
 * would call utility.library on the 68000.
 */
static void sample(void)
{
    if (!GetMsg(&port)) return;
    if (ending) {
        running = FALSE;
        Signal(owner, 1UL << end_bit);
        return;
    }
    total++;
    if (SysBase->ThisTask->tc_State == TS_RUN) busy++;
    noise ^= noise << 7;
    noise ^= noise >> 9;
    noise ^= noise << 8;
    timer->tr_node.io_Command = TR_ADDREQUEST;
    timer->tr_time.tv_secs = 0;
    timer->tr_time.tv_micro = SHORTEST + (noise & SPREAD);
    SendIO((struct IORequest *)timer);
}

BOOL cpuload_open(void)
{
    interrupt.is_Node.ln_Type = NT_INTERRUPT;
    interrupt.is_Node.ln_Name = (char *)"CPU load";
    interrupt.is_Code = (void (*)())sample;
    port.mp_Node.ln_Type = NT_MSGPORT;
    port.mp_Flags = PA_SOFTINT;
    port.mp_SigTask = (void *)&interrupt;
    port.mp_MsgList.lh_Head = (struct Node *)&port.mp_MsgList.lh_Tail;
    port.mp_MsgList.lh_Tail = NULL;
    port.mp_MsgList.lh_TailPred = (struct Node *)&port.mp_MsgList.lh_Head;

    owner = FindTask(NULL);
    ending = FALSE;
    busy = total = 0;
    if ((end_bit = AllocSignal(-1)) == -1) return FALSE;
    if (!(timer = (struct timerequest *)CreateIORequest(&port, sizeof *timer))) return FALSE;
    if (OpenDevice((STRPTR)TIMERNAME, UNIT_MICROHZ, (struct IORequest *)timer, 0)) {
        DeleteIORequest((struct IORequest *)timer);
        timer = NULL;
        return FALSE;
    }
    running = TRUE;
    timer->tr_node.io_Command = TR_ADDREQUEST;
    timer->tr_time.tv_secs = 0;
    timer->tr_time.tv_micro = SHORTEST;
    SendIO((struct IORequest *)timer);
    return TRUE;
}

void cpuload_close(void)
{
    if (timer) {
        /* the request is under way or in the interrupt, so let that end it */
        ending = TRUE;
        while (running) Wait(1UL << end_bit);
        CloseDevice((struct IORequest *)timer);
        DeleteIORequest((struct IORequest *)timer);
        timer = NULL;
    }
    if (end_bit != -1) FreeSignal(end_bit);
    end_bit = -1;
}

int cpuload_read(void)
{
    static int last = -1;
    ULONG b, t;

    if (total < FEWEST) return last;

    Disable();
    b = busy;
    t = total;
    busy = total = 0;
    Enable();
    last = (int)((b * 100 + t / 2) / t);
    return last;
}
