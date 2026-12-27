/**
 * @file main.c
 * @brief NetStatus: shows beside the clock of BenchBar whether there is a network.
 *
 * "Connected" means that a network interface is up and has an address.
 * Whether anything can be reached through it is not tested. The options are
 * described in applets/common/applet.h.
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
 */
#include <exec/types.h>

#include "applet.h"
#include "locale.h"
#include "netinfo.h"
#include "netpics.h"
#include "query.h"

#define APPNAME      "NetStatus"            /**< name of the program and of its symbol */
#define VERSION_TEXT "0.1 (25.12.2026)"     /**< version for $VER */

/** Version string for the Version command. */
static const char verstag[] __attribute__((used)) = "$VER: " APPNAME " " VERSION_TEXT;

/**
 * @brief Look at the network, see AppletProgram.look.
 * @param size Width and height of the picture.
 * @param[out] pixels The picture.
 * @param[out] hint The state, with the interfaces and their addresses.
 */
static void look(int size, ULONG *pixels, char *hint)
{
    static const LONG labels[NET_STATES] = { MSG_NOSTACK, MSG_DOWN, MSG_UP, MSG_UNKNOWN };
    NetInterface list[NET_INTERFACES];
    int count;
    NetState state = net_query(list, &count);

    net_describe(hint, BAR_HINT_SIZE, S(labels[state]), list, count);
    net_picture(state, size, pixels);
}

/**
 * @brief Program start, from the Shell or the Workbench.
 * @param argc Number of arguments, 0 when started from the Workbench.
 * @param argv The message of the Workbench then.
 * @return A DOS return code.
 */
int main(int argc, char **argv)
{
    static const AppletProgram netstatus = { APPNAME, MSG_ASK, 5, NULL, look, NULL, NULL,
                                             NULL, NULL, NULL };

    return applet_main(&netstatus, argc, argv);
}
