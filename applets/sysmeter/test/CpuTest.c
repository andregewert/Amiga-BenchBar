/**
 * @file CpuTest.c
 * @brief Tests cpuload.h on the Amiga, for the Shell.
 *
 * Makes loads of a known size with a task of its own and measures each of
 * them in two ways: with cpuload.h, and with a counting task of the lowest
 * priority. The three numbers of a line should be about the same; what else
 * runs in the system comes on top of the load.
 *
 * With WATCH it only shows the load by cpuload.h every second until Ctrl-C.
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
 */
#include <exec/execbase.h>
#include <exec/memory.h>
#include <devices/timer.h>
#include <dos/dos.h>
#include <dos/dostags.h>

#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/timer.h>

#include "cpuload.h"

#define PERIOD  97000       /**< the load is repeated after this time (microseconds) */
#define SECONDS 4           /**< length of a measurement */

/** The timer device, for ReadEClock(). */
#ifdef __GNUC__
struct Device *TimerBase = NULL;
#endif

static struct Task *parent;         /**< the main program */
static volatile BOOL stop_count;    /**< the counting task shall end */
static volatile BOOL stop_load;     /**< the load shall end */
static volatile ULONG counter;      /**< what the counting task has counted */
static volatile LONG load;          /**< the load to be made (percent) */

/** @brief The end of a task: tell the parent, which waits until it is gone. */
static void leave(void)
{
    /* ends with the task, so the program is not unloaded before */
    Forbid();
    Signal(parent, SIGBREAKF_CTRL_E);
}

/** @brief The counting task. */
static void count_task(void)
{
    while (!stop_count) counter++;
    leave();
}

/** @brief The task that makes the load. */
static void load_task(void)
{
    struct MsgPort *port = CreateMsgPort();
    struct timerequest *timer = (struct timerequest *)CreateIORequest(port, sizeof *timer);

    if (timer && !OpenDevice((STRPTR)TIMERNAME, UNIT_MICROHZ, (struct IORequest *)timer, 0)) {
        while (!stop_load) {
            struct EClockVal start, now;
            ULONG rate = ReadEClock(&start), ticks, work = load;

            /* microseconds would overflow */
            ticks = rate / 100 * work / 100 * (PERIOD / 1000) / 10;
            while (work && !stop_load) {
                ReadEClock(&now);
                if (now.ev_lo - start.ev_lo >= ticks && work < 100) break;
            }
            if (stop_load) break;
            timer->tr_node.io_Command = TR_ADDREQUEST;
            timer->tr_time.tv_secs = 0;
            timer->tr_time.tv_micro = PERIOD / 100 * (100 - work);
            DoIO((struct IORequest *)timer);
        }
        CloseDevice((struct IORequest *)timer);
    }
    if (timer) DeleteIORequest((struct IORequest *)timer);
    if (port) DeleteMsgPort(port);
    leave();
}

/**
 * @brief Start one of the tasks.
 * @param entry Its function.
 * @param name Its name.
 * @param pri Its priority.
 * @return The task or NULL.
 */
static struct Task *start(void (*entry)(void), const char *name, LONG pri)
{
    return (struct Task *)CreateNewProcTags(NP_Entry, (ULONG)entry, NP_Name, (ULONG)name,
                                            NP_Priority, pri, NP_StackSize, 4096, TAG_DONE);
}

/**
 * @brief End one of the tasks.
 * @param task The task, may be NULL.
 * @param flag Its flag.
 */
static void stop(struct Task *task, volatile BOOL *flag)
{
    if (!task) return;
    SetSignal(0, SIGBREAKF_CTRL_E);
    *flag = TRUE;
    SetTaskPri(task, 0);
    Wait(SIGBREAKF_CTRL_E);
}

/**
 * @brief Let the counting task count.
 * @param pri Its priority.
 * @param ticks How long.
 * @return How often it has counted per tick, 0 if it could not be started.
 */
static ULONG count(LONG pri, LONG ticks)
{
    struct Task *task;
    ULONG n;

    stop_count = FALSE;
    if (!(task = start(count_task, "CpuTest counter", pri))) return 0;
    Delay(5);       /* until it runs */
    n = counter;
    Delay(ticks);
    n = counter - n;
    stop(task, &stop_count);
    return n / ticks;
}

/**
 * @brief Measure all loads.
 * @return FALSE if it was cancelled or not possible.
 */
static BOOL measure(void)
{
    static const LONG loads[] = { 0, 10, 25, 50, 75, 90, 100 };
    struct Task *task;
    ULONG most, per_tick, i;
    BOOL ok = TRUE;

    /* above all others, only below this program: nothing but interrupts takes its time */
    SetTaskPri(parent, 22);
    most = count(21, 50);
    SetTaskPri(parent, 5);
    if (!most) return FALSE;

    stop_load = FALSE;
    if (!(task = start(load_task, "CpuTest load", 0))) return FALSE;
    PutStr((STRPTR)"\n  Load  Samples  Counter  Idle/s  Switches/s\n");
    for (i = 0; ok && i < sizeof loads / sizeof *loads; i++) {
        ULONG idle, switches;
        LONG samples;

        load = loads[i];
        Delay(10);
        cpuload_read();
        idle = SysBase->IdleCount;
        switches = SysBase->DispCount;
        Delay(SECONDS * TICKS_PER_SECOND);
        samples = cpuload_read();
        idle = SysBase->IdleCount - idle;
        switches = SysBase->DispCount - switches;
        per_tick = count(-127, SECONDS * TICKS_PER_SECOND);
        if (per_tick > most) per_tick = most;
        Printf((STRPTR)"%4ld %%   %4ld %%   %4ld %%  %6ld      %6ld\n", (LONG)loads[i], samples,
               100 - (LONG)(per_tick / (most / 100 + 1)), idle / SECONDS, switches / SECONDS);
        if (CheckSignal(SIGBREAKF_CTRL_C)) ok = FALSE;
    }
    stop(task, &stop_load);
    return ok;
}

/** @brief Show the load every second until Ctrl-C. */
static void watch(void)
{
    PutStr((STRPTR)"Ctrl-C ends it\n");
    while (!CheckSignal(SIGBREAKF_CTRL_C)) {
        Delay(TICKS_PER_SECOND);
        Printf((STRPTR)"%3ld %%\n", (LONG)cpuload_read());
    }
}

/**
 * @brief Program start.
 * @return A DOS return code.
 */
int main(void)
{
    LONG args[1] = { FALSE };
    struct RDArgs *rda = ReadArgs((STRPTR)"WATCH/S", args, NULL);
    struct timerequest *timer;
    struct MsgPort *port;
    BYTE pri;

    if (!rda) {
        PrintFault(IoErr(), (STRPTR)"CpuTest");
        return RETURN_ERROR;
    }
    parent = FindTask(NULL);
    pri = parent->tc_Node.ln_Pri;
    Printf((STRPTR)"exec %ld.%ld, CPU flags $%lx\n", (LONG)SysBase->LibNode.lib_Version,
           (LONG)SysBase->LibNode.lib_Revision, (ULONG)SysBase->AttnFlags);
    Printf((STRPTR)"Chip %ld of %ld KB free, Fast %ld of %ld KB free\n",
           AvailMem(MEMF_CHIP) >> 10, AvailMem(MEMF_CHIP | MEMF_TOTAL) >> 10,
           AvailMem(MEMF_FAST) >> 10, AvailMem(MEMF_FAST | MEMF_TOTAL) >> 10);
    port = CreateMsgPort();
    timer = (struct timerequest *)CreateIORequest(port, sizeof *timer);
    if (timer && !OpenDevice((STRPTR)TIMERNAME, UNIT_MICROHZ, (struct IORequest *)timer, 0)) {
        TimerBase = timer->tr_node.io_Device;
        if (!cpuload_open()) PutStr((STRPTR)"The samples cannot be started\n");
        else if (args[0]) watch();
        else if (!measure()) PutStr((STRPTR)"Cancelled\n");
        cpuload_close();
        CloseDevice((struct IORequest *)timer);
    }
    if (timer) DeleteIORequest((struct IORequest *)timer);
    if (port) DeleteMsgPort(port);
    SetTaskPri(parent, pri);
    FreeArgs(rda);
    return RETURN_OK;
}
