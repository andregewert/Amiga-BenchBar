/**
 * @file netpics.h
 * @brief The pictures of NetStatus (portable).
 */
#ifndef NETPICS_H
#define NETPICS_H

#include "netinfo.h"

/**
 * @brief The picture for a state: two computers, with a mark for the state.
 * @param state The state.
 * @param size Width and height: 16, 24 or 32.
 * @param[out] pixels size * size pixels 0xAARRGGBB, opaque or 0.
 */
void net_picture(NetState state, int size, unsigned int *pixels);

#endif
