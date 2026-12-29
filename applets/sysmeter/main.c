/**
 * @file main.c
 * @brief SysMeter: shows the load of the CPU and the used memory as bars.
 *
 * The options are described in applets/common/applet.h; there are in addition
 * the colours CPUCOLOR, HIGHCOLOR, CHIPCOLOR, FASTCOLOR, OFFCOLOR and
 * GROUNDCOLOR, see colour_parse().
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
 */
#include <exec/types.h>
#include <exec/memory.h>

#include <proto/exec.h>

#include "applet.h"
#include "colour.h"
#include "cpuload.h"
#include "locale.h"
#include "meter.h"

#define APPNAME      "SysMeter"             /**< name of the program and of its symbol */
#define VERSION_TEXT "1.0 (29.12.2026)"     /**< version for $VER */

/** Version string for the Version command. */
static const char verstag[] __attribute__((used)) = "$VER: " APPNAME " " VERSION_TEXT;

static MeterColours colours;    /**< the colours */

/** Names of the options, in the order that set_option() knows. */
static const char *const options[] = {
    "CPUCOLOR", "HIGHCOLOR", "CHIPCOLOR", "FASTCOLOR", "OFFCOLOR", "GROUNDCOLOR", NULL
};

/**
 * @brief Take over an option, see AppletProgram.option.
 * @param i Its number in #options.
 * @param value The colour.
 * @return FALSE if it is none.
 */
static BOOL set_option(int i, const char *value)
{
    unsigned int *const places[] = {
        &colours.cpu, &colours.high, &colours.chip, &colours.fast, &colours.off, &colours.ground
    };

    return colour_parse(value, places[i]) != 0;
}

/**
 * @brief Look at the system, see AppletProgram.look.
 * @param size Width and height of the picture.
 * @param[out] pixels The bars.
 * @param[out] hint The values.
 */
static void look(int size, ULONG *pixels, char *hint)
{
    MeterNumbers numbers;
    MeterValues v;

    v.cpu = cpuload_read();
    if (v.cpu < 0) v.cpu = 0;
    v.chip_free = AvailMem(MEMF_CHIP) >> 10;
    v.chip_total = AvailMem(MEMF_CHIP | MEMF_TOTAL) >> 10;
    v.fast_free = AvailMem(MEMF_FAST) >> 10;
    v.fast_total = AvailMem(MEMF_FAST | MEMF_TOTAL) >> 10;
    meter_draw(&v, &colours, size, pixels);
    numbers.separator = locale_grouping(&numbers.groups);
    meter_describe(&v, S(MSG_FREE), &numbers, hint, BAR_HINT_SIZE);
}

/**
 * @brief Program start, from the Shell or the Workbench.
 * @param argc Number of arguments, 0 when started from the Workbench.
 * @param argv The message of the Workbench then.
 * @return A DOS return code.
 */
int main(int argc, char **argv)
{
    static const AppletProgram sysmeter = {
        .name = APPNAME, .again = -1, .interval = 2, .look = look,
        .options = options, .option = set_option
    };
    int rc;

    colours = meter_colours;
    /* if this fails, the memory is shown nevertheless */
    cpuload_open();
    rc = applet_main(&sysmeter, argc, argv);
    cpuload_close();
    return rc;
}
