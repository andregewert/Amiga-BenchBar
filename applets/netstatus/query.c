/**
 * @file query.c
 * @brief Asks the TCP/IP stack for its interfaces.
 *
 * SIOCGIFCONF and SIOCGIFFLAGS come from BSD. AmiTCP, Roadshow and the
 * library that Amiberry emulates know them. Roadshow has functions of its own
 * for this, too, but the others do not.
 */
#include <exec/execbase.h>
#include <exec/libraries.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>

#include <proto/exec.h>
#include <proto/bsdsocket.h>

#include <string.h>

#include "query.h"

#define LIBRARY "bsdsocket.library"     /**< the library of every stack */

struct Library *SocketBase = NULL;      /**< only open during net_query() */

/**
 * @brief Test whether a stack has its library in memory.
 *
 * The one of an emulator may be a resident module that nobody has opened yet.
 *
 * @return TRUE if it has.
 */
static BOOL stack_present(void)
{
    BOOL found;

    Forbid();
    found = FindName(&SysBase->LibList, (STRPTR)LIBRARY) != NULL;
    Permit();
    return found || FindResident((STRPTR)LIBRARY) != NULL;
}

/**
 * @brief Test whether an interface can be used.
 * @param s A socket.
 * @param name Name of the interface.
 * @return FALSE if it is down or the loopback one.
 */
static BOOL is_up(LONG s, const char *name)
{
    struct ifreq request;

    memset(&request, 0, sizeof request);
    memcpy(request.ifr_name, name, NET_NAME);
    /* who gives it an address but no flags is believed */
    if (IoctlSocket(s, SIOCGIFFLAGS, (APTR)&request) < 0) return TRUE;
    return (request.ifr_flags & IFF_UP) && !(request.ifr_flags & IFF_LOOPBACK);
}

NetState net_query(NetInterface list[NET_INTERFACES], int *count)
{
    static ULONG buffer[1024 / sizeof(ULONG)];
    struct ifconf conf;
    NetState state = NET_UNKNOWN;
    LONG s;
    int i, n;

    *count = 0;
    if (!stack_present()) return NET_NOSTACK;
    if (!(SocketBase = OpenLibrary((STRPTR)LIBRARY, 3))) return NET_NOSTACK;
    if ((s = socket(AF_INET, SOCK_DGRAM, 0)) >= 0) {
        conf.ifc_len = sizeof buffer;
        conf.ifc_buf = (APTR)buffer;
        if (IoctlSocket(s, SIOCGIFCONF, (APTR)&conf) >= 0) {
            n = net_parse((const unsigned char *)buffer, conf.ifc_len, list, NET_INTERFACES);
            for (i = 0; i < n; i++) {
                if (is_up(s, list[i].name)) list[(*count)++] = list[i];
            }
            state = *count ? NET_UP : NET_DOWN;
        }
        CloseSocket(s);
    }
    CloseLibrary(SocketBase);
    SocketBase = NULL;
    return state;
}
