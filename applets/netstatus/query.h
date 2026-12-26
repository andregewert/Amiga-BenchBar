/**
 * @file query.h
 * @brief Asks the TCP/IP stack for its interfaces.
 */
#ifndef QUERY_H
#define QUERY_H

#include "netinfo.h"

/**
 * @brief Look at the network.
 *
 * Never starts a stack: bsdsocket.library is only opened if it is in memory
 * already. It is closed again each time, because AmiTCP cannot end while
 * someone has it open.
 *
 * @param[out] list The interfaces that are up and have an address.
 * @param[out] count Their number.
 * @return The state.
 */
NetState net_query(NetInterface list[NET_INTERFACES], int *count);

#endif
