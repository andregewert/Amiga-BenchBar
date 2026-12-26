/**
 * @file cpuload.h
 * @brief How busy the CPU is, by samples at irregular times.
 *
 * AmigaOS does not tell this. A task of the lowest priority that counts would
 * find out, but keeps the CPU busy all the time: it gets warm, and an emulator
 * takes the full power of its host. So timer.device causes a software
 * interrupt about 50 times a second, which looks whether it has interrupted a
 * running task.
 *
 * This relies on something that is not documented: while no task is ready,
 * exec waits inside the switch of the last task, so SysBase->ThisTask still
 * points to it, and its state is not TS_RUN any more. CpuTest compares the
 * result with a counting task: with exec 47.8 on a 68030 and exec 47.13 in
 * Amiberry both differ by 3 percent points at most.
 *
 * The time between two samples varies, else tasks that wake up with the
 * vertical blank would be seen always or never. Interrupts themselves are not
 * seen.
 */
#ifndef CPULOAD_H
#define CPULOAD_H

#include <exec/types.h>

/**
 * @brief Start the samples.
 * @return FALSE if that is not possible; cpuload_close() is allowed then, too.
 */
BOOL cpuload_open(void);

/** @brief End them. Has to be called by the task that has called cpuload_open(). */
void cpuload_close(void);

/**
 * @brief The load since the last call.
 *
 * Soon after the last call there are too few samples; they are kept then, and
 * the last result is returned again.
 *
 * @return Percent, or -1 if there are no samples yet.
 */
int cpuload_read(void);

#endif
