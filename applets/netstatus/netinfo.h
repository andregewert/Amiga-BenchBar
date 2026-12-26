/**
 * @file netinfo.h
 * @brief What NetStatus knows about the network (portable).
 *
 * Reads the answer of a TCP/IP stack to SIOCGIFCONF. All stacks for the
 * Amiga use the layout of 4.4BSD: 16 bytes for the name of the interface,
 * then its address, a struct sockaddr that starts with its length and its
 * family. An address with more than 16 bytes makes the record longer.
 */
#ifndef NETINFO_H
#define NETINFO_H

#define NET_NAME       16   /**< bytes for the name of an interface */
#define NET_INTERFACES 8    /**< most interfaces that are looked at */

/** The states, in the order of the pictures. */
typedef enum NetState {
    NET_NOSTACK,    /**< no TCP/IP stack is running */
    NET_DOWN,       /**< there is no interface with an address */
    NET_UP,         /**< there is one */
    NET_UNKNOWN,    /**< the stack does not answer the question */
    NET_STATES      /**< number of states */
} NetState;

/** An interface with an address. */
typedef struct NetInterface {
    char name[NET_NAME + 1];    /**< its name, such as eth0 */
    unsigned char address[4];   /**< its IPv4 address */
} NetInterface;

/**
 * @brief Find the interfaces that lead to a network.
 *
 * Leaves out what has no IPv4 address and the loopback interface.
 *
 * @param data The answer to SIOCGIFCONF.
 * @param length Its length in bytes.
 * @param[out] list The interfaces.
 * @param max Size of the list.
 * @return Their number.
 */
int net_parse(const unsigned char *data, long length, NetInterface *list, int max);

/**
 * @brief Make the text for the hint.
 *
 * "Connected - eth0: 192.168.1.5, eth1: 10.0.0.1"; interfaces that do not
 * fit are left out as a whole.
 *
 * @param[out] text The text.
 * @param size Its size.
 * @param label The beginning; it is cut off if it is too long.
 * @param list The interfaces.
 * @param count Their number.
 */
void net_describe(char *text, int size, const char *label, const NetInterface *list, int count);

#endif
