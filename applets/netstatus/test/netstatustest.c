/**
 * @file netstatustest.c
 * @brief Host test of the portable modules of NetStatus.
 */
#include <stdio.h>
#include <string.h>

#include "netinfo.h"
#include "netpics.h"

static int failed;  /**< number of failed checks */

/** Check a condition and report it with its line. */
#define CHECK(c) do { if (!(c)) { printf("line %d: %s\n", __LINE__, #c); failed++; } } while (0)

static unsigned char data[512];     /**< an answer to SIOCGIFCONF */
static long used;                   /**< its length */

/**
 * @brief Add a record to the answer.
 * @param name Name of the interface.
 * @param length Length of the address.
 * @param family Its family.
 * @param a First byte of the IP address.
 * @param d Last byte.
 */
static void add(const char *name, int length, int family, int a, int d)
{
    unsigned char *p = data + used;
    size_t n = strlen(name);

    memcpy(p, name, n < 16 ? n : 16);
    p[16] = length;
    p[17] = family;
    p[20] = a;
    p[23] = d;
    used += 16 + (length > 16 ? length : 16);
}

/**
 * @brief Run all tests.
 * @return 0 if all checks passed.
 */
int main(void)
{
    NetInterface list[NET_INTERFACES];
    unsigned int pixels[NET_STATES][32 * 32];
    char text[80], small[30];
    int i, k, size;

    CHECK(net_parse(data, 0, list, NET_INTERFACES) == 0);
    add("lo0", 16, 2, 127, 1);
    add("eth0", 20, 18, 0, 0);          /* a longer address of another family */
    add("eth0", 16, 2, 192, 5);
    add("ppp0", 16, 2, 0, 0);           /* has no address yet */
    add("sixteen-letters!", 0, 2, 10, 255);
    CHECK(net_parse(data, used, list, NET_INTERFACES) == 2);
    CHECK(!strcmp(list[0].name, "eth0") && list[0].address[0] == 192 && list[0].address[3] == 5);
    CHECK(!strcmp(list[1].name, "sixteen-letters!"));
    CHECK(net_parse(data, used, list, 1) == 1);
    CHECK(net_parse(data, used - 1, list, NET_INTERFACES) == 1);

    net_parse(data, used, list, NET_INTERFACES);
    net_describe(text, sizeof text, "Connected", list, 2);
    CHECK(!strcmp(text, "Connected - eth0: 192.0.0.5, sixteen-letters!: 10.0.0.255"));
    net_describe(text, sizeof text, "Not connected", list, 0);
    CHECK(!strcmp(text, "Not connected"));
    net_describe(small, sizeof small, "Connected", list, 2);
    CHECK(!strcmp(small, "Connected - eth0: 192.0.0.5"));
    net_describe(small, 5, "Connected", list, 2);
    CHECK(!strcmp(small, "Conn"));

    for (size = 16; size <= 32; size += 8) {
        for (i = 0; i < NET_STATES; i++) {
            net_picture(i, size, pixels[i]);
            for (k = 0; k < size * size; k++) CHECK(!pixels[i][k] || pixels[i][k] >> 24 == 255);
            for (k = 0; k < i; k++) CHECK(memcmp(pixels[i], pixels[k], size * size * sizeof *pixels[i]));
        }
    }
    puts(failed ? "FAILED" : "all tests passed");
    return failed != 0;
}
