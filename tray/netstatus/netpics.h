/**
 * @file netpics.h
 * @brief The pictures of NetStatus (portable).
 */
#ifndef NETPICS_H
#define NETPICS_H

#include "netinfo.h"

#define PICTURE_SIZE 16     /**< width and height, BAR_SYMBOL_SIZE */

/**
 * @brief The picture for a state: two computers, with a mark for the state.
 * @param state The state.
 * @param[out] pixels #PICTURE_SIZE * #PICTURE_SIZE pixels 0xAARRGGBB, opaque or 0.
 */
void net_picture(NetState state, unsigned int *pixels);

#endif
