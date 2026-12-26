/**
 * @file netinfo.c
 * @brief What NetStatus knows about the network (portable).
 */
#include <string.h>

#include "netinfo.h"

#define SOCKADDR   16   /**< shortest struct sockaddr */
#define FAMILY_IP4 2    /**< AF_INET */

int net_parse(const unsigned char *data, long length, NetInterface *list, int max)
{
    int count = 0;

    while (length >= NET_NAME + SOCKADDR && count < max) {
        const unsigned char *a = data + NET_NAME, *ip = a + 4;
        long size = NET_NAME + (a[0] > SOCKADDR ? a[0] : SOCKADDR);

        /* 127.x.x.x is the computer itself */
        if (a[1] == FAMILY_IP4 && ip[0] != 127 && (ip[0] | ip[1] | ip[2] | ip[3])) {
            memcpy(list[count].name, data, NET_NAME);
            list[count].name[NET_NAME] = 0;
            memcpy(list[count].address, ip, 4);
            count++;
        }
        data += size;
        length -= size;
    }
    return count;
}

/**
 * @brief Write a byte as a decimal number.
 * @param[out] d Where to write.
 * @param n The number.
 * @return The end of the number.
 */
static char *decimal(char *d, unsigned n)
{
    if (n >= 100) *d++ = '0' + n / 100;
    if (n >= 10) *d++ = '0' + n / 10 % 10;
    *d++ = '0' + n % 10;
    return d;
}

void net_describe(char *text, int size, const char *label, const NetInterface *list, int count)
{
    char part[3 + NET_NAME + 2 + 16], *d;
    int used = 0, length, i, k;

    while (label[used] && used < size - 1) {
        text[used] = label[used];
        used++;
    }
    for (i = 0; i < count; i++) {
        strcpy(part, i ? ", " : " - ");
        strcat(part, list[i].name);
        strcat(part, ": ");
        d = part + strlen(part);
        for (k = 0; k < 4; k++) {
            if (k) *d++ = '.';
            d = decimal(d, list[i].address[k]);
        }
        length = d - part;
        if (used + length >= size) break;
        memcpy(text + used, part, length);
        used += length;
    }
    text[used] = 0;
}
