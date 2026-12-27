/**
 * @file ilbm.c
 * @brief Write pictures as IFF ILBM, line by line (portable).
 */
#include <string.h>

#include "ilbm.h"

#define COMPRESSED 1    /**< BMHD: the lines are compressed with ByteRun1 */
#define PLANE      (ILBM_WIDTH_MAX / 8)     /**< distance of the planes in the buffer */

/**
 * @brief Write a number of two bytes.
 * @param p Where to.
 * @param n The number.
 * @return The place behind it.
 */
static unsigned char *put_word(unsigned char *p, unsigned int n)
{
    *p++ = n >> 8;
    *p++ = n;
    return p;
}

/**
 * @brief Write a number of four bytes.
 * @param p Where to.
 * @param n The number.
 * @return The place behind it.
 */
static unsigned char *put_long(unsigned char *p, unsigned int n)
{
    return put_word(put_word(p, n >> 16), n & 0xFFFF);
}

/**
 * @brief Write the beginning of a chunk.
 * @param p Where to.
 * @param id Its name, four characters.
 * @param length Its length.
 * @return The place behind it.
 */
static unsigned char *put_chunk(unsigned char *p, const char *id, unsigned int length)
{
    memcpy(p, id, 4);
    return put_long(p + 4, length);
}

long ilbm_header(const IlbmInfo *info, long body, unsigned char *out)
{
    unsigned char *p = put_chunk(out, "FORM", 0);
    long length;

    memcpy(p, "ILBM", 4);
    p = put_chunk(p + 4, "BMHD", 20);
    p = put_word(p, info->width);
    p = put_word(p, info->height);
    p = put_long(p, 0);             /* position */
    *p++ = info->depth;
    *p++ = 0;                       /* no mask */
    *p++ = COMPRESSED;
    *p++ = 0;
    p = put_word(p, 0);             /* no transparent colour */
    *p++ = info->x_aspect;
    *p++ = info->y_aspect;
    p = put_word(p, info->width);   /* size of the page */
    p = put_word(p, info->height);
    if (info->depth <= 8) {
        length = 3L << info->depth;
        p = put_chunk(p, "CMAP", length);
        memcpy(p, info->palette, length);
        p += length;                /* even: there are at least two colours */
    }
    if (info->mode) p = put_long(put_chunk(p, "CAMG", 4), info->mode);
    p = put_chunk(p, "BODY", body);
    length = p - out;
    put_long(out + 4, length - 8 + body + (body & 1));
    return length;
}

/**
 * @brief Compress bytes with ByteRun1.
 * @param in The bytes.
 * @param n Their number.
 * @param out Where to; one byte more for each 128 at most.
 * @return The place behind the result.
 */
static unsigned char *pack(const unsigned char *in, long n, unsigned char *out)
{
    const unsigned char *end = in + n;

    while (in < end) {
        const unsigned char *p = in + 1;

        if (p < end && *p == *in) {
            while (p < end && *p == *in && p - in < 128) p++;
            *out++ = 257 - (p - in);
            *out++ = *in;
        } else {
            /* up to the next three equal bytes: two alone save nothing */
            while (p < end && p - in < 128 && !(end - p > 2 && p[0] == p[1] && p[1] == p[2])) p++;
            *out++ = p - in - 1;
            memcpy(out, in, p - in);
            out += p - in;
        }
        in = p;
    }
    return out;
}

/**
 * @brief Turn eight pixels into a byte for each of eight planes.
 * @param in The first pixel.
 * @param step Distance of the pixels in bytes.
 * @param[out] out The byte of plane 0; the others follow at the distance PLANE.
 */
static void turn(const unsigned char *in, int step, unsigned char *out)
{
    unsigned int a, b, t;

    a = (unsigned int)in[0] << 24 | (unsigned int)in[step] << 16 | (unsigned int)in[2 * step] << 8 | in[3 * step];
    in += 4 * step;
    b = (unsigned int)in[0] << 24 | (unsigned int)in[step] << 16 | (unsigned int)in[2 * step] << 8 | in[3 * step];
    /* mirror a square of 8 * 8 bits: within blocks of 2 * 2, then 4 * 4, then 8 * 8 */
    t = (a ^ a >> 7) & 0x00AA00AA;
    a ^= t ^ t << 7;
    t = (b ^ b >> 7) & 0x00AA00AA;
    b ^= t ^ t << 7;
    t = (a ^ a >> 14) & 0x0000CCCC;
    a ^= t ^ t << 14;
    t = (b ^ b >> 14) & 0x0000CCCC;
    b ^= t ^ t << 14;
    t = (a & 0xF0F0F0F0) | (b >> 4 & 0x0F0F0F0F);
    b = (a << 4 & 0xF0F0F0F0) | (b & 0x0F0F0F0F);
    a = t;
    out[7 * PLANE] = a >> 24;
    out[6 * PLANE] = a >> 16;
    out[5 * PLANE] = a >> 8;
    out[4 * PLANE] = a;
    out[3 * PLANE] = b >> 24;
    out[2 * PLANE] = b >> 16;
    out[1 * PLANE] = b >> 8;
    out[0] = b;
}

long ilbm_row(const IlbmInfo *info, const unsigned char *pixels, unsigned char *out)
{
    static unsigned char planes[8 * PLANE];
    int step = info->depth == 24 ? 3 : 1, depth = info->depth == 24 ? 8 : info->depth;
    long full = info->width / 8, bytes = (info->width + 15) / 16 * 2, x;
    int rest = info->width % 8, colour, i;
    unsigned char last[8 * 3], *p = out;

    for (colour = 0; colour < step; colour++) {
        const unsigned char *in = pixels + colour;

        for (i = 0; i < depth; i++) planes[i * PLANE + bytes - 1] = 0;
        for (x = 0; x < full; x++, in += 8 * step) turn(in, step, planes + x);
        if (rest) {
            memset(last, 0, sizeof last);
            for (i = 0; i < rest; i++) last[i] = in[i * step];
            turn(last, 1, planes + full);
        }
        for (i = 0; i < depth; i++) p = pack(planes + i * PLANE, bytes, p);
    }
    return p - out;
}
