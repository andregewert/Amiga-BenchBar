/**
 * @file clipdev.c
 * @brief The clipboard of the system: notice changes, read and write texts.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <devices/clipboard.h>
#include <utility/hooks.h>

#include <proto/exec.h>

#include "clipdev.h"
#include "clips.h"

#define SKIP 0x1000000  /**< bytes to skip at once; not so many that offset + length overflows */

static struct MsgPort *port;        /**< replies of the device */
static struct IOClipReq *io;        /**< the request, NULL if the device is not open */
static struct Task *task;           /**< this program */
static BYTE signal_bit = -1;        /**< the signal for changes, -1: none */
static volatile BOOL changed;       /**< whether there was a change, see clipdev_changed() */

/**
 * @brief Notice a change. Runs in a foreign task.
 * @param hook The hook.
 * @param unit The unit of the device.
 * @param msg What has happened.
 * @return 0.
 */
static ULONG notice(register struct Hook *hook __asm("a0"), register APTR unit __asm("a2"),
                    register struct ClipHookMsg *msg __asm("a1"))
{
    if (msg->chm_ChangeCmd != CBD_POST) {
        changed = TRUE;
        Signal(task, 1UL << signal_bit);
    }
    return 0;
}

static struct Hook hook = { { NULL, NULL }, (ULONG (*)())notice, NULL, NULL };   /**< calls notice() */

/**
 * @brief Carry out a command.
 * @param command The command.
 * @param data Its data.
 * @param length Their length.
 * @return TRUE on success; the number of bytes is in io->io_Actual.
 */
static BOOL carry_out(UWORD command, const void *data, ULONG length)
{
    io->io_Command = command;
    io->io_Data = (STRPTR)data;
    io->io_Length = length;
    io->io_Actual = 0;
    return DoIO((struct IORequest *)io) == 0;
}

BOOL clipdev_open(void)
{
    task = FindTask(NULL);
    if ((signal_bit = AllocSignal(-1)) < 0) return FALSE;
    port = CreateMsgPort();
    io = (struct IOClipReq *)CreateIORequest(port, sizeof *io);
    if (io && OpenDevice((STRPTR)"clipboard.device", PRIMARY_CLIP, (struct IORequest *)io, 0)) {
        DeleteIORequest((struct IORequest *)io);
        io = NULL;
    }
    if (!io) return FALSE;
    changed = TRUE;
    if (carry_out(CBD_CHANGEHOOK, &hook, 1)) return TRUE;
    /* there is no hook to be removed */
    CloseDevice((struct IORequest *)io);
    DeleteIORequest((struct IORequest *)io);
    io = NULL;
    return FALSE;
}

void clipdev_close(void)
{
    if (io) {
        carry_out(CBD_CHANGEHOOK, &hook, 0);
        CloseDevice((struct IORequest *)io);
        DeleteIORequest((struct IORequest *)io);
        io = NULL;
    }
    if (port) DeleteMsgPort(port);
    port = NULL;
    if (signal_bit >= 0) FreeSignal(signal_bit);
    signal_bit = -1;
}

ULONG clipdev_signal(void)
{
    return io ? 1UL << signal_bit : 0;
}

BOOL clipdev_changed(void)
{
    if (!io || !changed) return FALSE;
    changed = FALSE;
    return TRUE;
}

char *clipdev_read(LONG *length)
{
    unsigned char header[CLIP_HEADER];
    char *text = NULL;
    LONG size;

    *length = 0;
    io->io_ClipID = 0;
    io->io_Offset = 0;
    if (!carry_out(CMD_READ, header, sizeof header)) return NULL;
    if (io->io_Actual == sizeof header && (size = clip_follows(header)) > 0 &&
        (text = AllocVec(size, MEMF_ANY)) && carry_out(CMD_READ, text, size))
        *length = clip_unpack(text, io->io_Actual);
    /* others cannot write before somebody has read past the end */
    while (carry_out(CMD_READ, NULL, SKIP) && io->io_Actual) ;
    if (*length) return text;
    FreeVec(text);
    return NULL;
}

BOOL clipdev_write(const char *text, LONG length)
{
    LONG size = clip_size(length);
    char *file = AllocVec(size, MEMF_ANY);
    BOOL ok;

    if (!file) return FALSE;
    clip_pack(text, length, file);
    io->io_ClipID = 0;
    io->io_Offset = 0;
    ok = carry_out(CMD_WRITE, file, size);
    /* also after a failure, as it ends the writing */
    if (!carry_out(CMD_UPDATE, NULL, 0)) ok = FALSE;
    FreeVec(file);
    return ok;
}
