/**
 * @file image.c
 * @brief Pictures with 32 bits per pixel: scaling and mixing (portable).
 */
#include <string.h>

#include "image.h"

#define ALPHA(p) ((p) >> 24)    /**< alpha of a pixel */

/**
 * @brief Overlap of a source pixel with a target pixel on one axis.
 *
 * Both are measured in units in which a source pixel is @p out and a target
 * pixel @p in long.
 *
 * @param s The source pixel.
 * @param d The target pixel.
 * @param in Number of source pixels.
 * @param out Number of target pixels.
 * @return Length of the overlap.
 */
static unsigned int overlap(int s, int d, int in, int out)
{
    int a = s * out, b = a + out, from = d * in, to = from + in;

    if (a < from) a = from;
    if (b > to) b = to;
    return b > a ? b - a : 0;
}

/**
 * @brief Average of the area that becomes one pixel.
 *
 * Colours count as much as they are opaque. The sums stay below 2^32: the
 * weights add up to w * h, at most 2^20, and are multiplied by 8 bits.
 *
 * @param src First pixel of the area that is scaled.
 * @param pitch Pixels per line of the source.
 * @param w Width of the area.
 * @param h Height of the area.
 * @param x Column of the target pixel.
 * @param y Line of the target pixel.
 * @param tw Width of the target.
 * @param th Height of the target.
 * @return The pixel.
 */
static Argb average(const Argb *src, int pitch, int w, int h, int x, int y, int tw, int th)
{
    unsigned int a = 0, r = 0, g = 0, b = 0, total = (unsigned int)w * h;
    int sx, sy;

    for (sy = y * h / th; sy < h && sy * th < (y + 1) * h; sy++) {
        unsigned int wy = overlap(sy, y, h, th);

        for (sx = x * w / tw; sx < w && sx * tw < (x + 1) * w; sx++) {
            Argb p = src[sy * pitch + sx];
            unsigned int f = wy * overlap(sx, x, w, tw), pa = ALPHA(p);

            if (!pa) continue;
            a += f * pa;
            r += f * ((((p >> 16) & 255) * pa + 127) / 255);
            g += f * ((((p >> 8) & 255) * pa + 127) / 255);
            b += f * (((p & 255) * pa + 127) / 255);
        }
    }
    a = (a + total / 2) / total;
    if (!a) return 0;
    r = ((r + total / 2) / total * 255 + a / 2) / a;
    g = ((g + total / 2) / total * 255 + a / 2) / a;
    b = ((b + total / 2) / total * 255 + a / 2) / a;
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    return a << 24 | r << 16 | g << 8 | b;
}

/**
 * @brief Find the smallest area with all visible pixels.
 * @param src The pixels.
 * @param w Their width.
 * @param h Their height.
 * @param[out] left Left edge of the area.
 * @param[out] top Its upper edge.
 * @param[out] width Its width.
 * @param[out] height Its height.
 * @return 0 if nothing is visible.
 */
static int find_motif(const Argb *src, int w, int h, int *left, int *top, int *width, int *height)
{
    int x0 = w, y0 = h, x1 = -1, y1 = -1, x, y;

    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            if (!ALPHA(src[y * w + x])) continue;
            if (x < x0) x0 = x;
            if (x > x1) x1 = x;
            if (y < y0) y0 = y;
            y1 = y;
        }
    }
    *left = x0;
    *top = y0;
    *width = x1 + 1 - x0;
    *height = y1 + 1 - y0;
    return x1 >= 0;
}

int image_square_pixels(Argb *pix, int w, int h)
{
    int left, top, width, height, y;

    if (!find_motif(pix, w, h, &left, &top, &width, &height) || width * 5 < height * 8) return h;
    for (y = h - 1; y >= 0; y--) {
        /* from below, so no line is overwritten before it was copied */
        memmove(pix + (2 * y + 1) * w, pix + y * w, w * sizeof *pix);
        memmove(pix + 2 * y * w, pix + y * w, w * sizeof *pix);
    }
    return 2 * h;
}

void image_fit(const Argb *src, int w, int h, Argb *dst, int size)
{
    int x0, y0, x1, y1, x, y, tw, th, left, top;

    memset(dst, 0, sizeof *dst * size * size);
    if (!find_motif(src, w, h, &x0, &y0, &x1, &y1)) return;

    src += y0 * w + x0;
    tw = x1;
    th = y1;
    if (tw > size || th > size) {
        int longer = tw > th ? tw : th;

        tw = (tw * size + longer / 2) / longer;
        th = (th * size + longer / 2) / longer;
        if (!tw) tw = 1;
        if (!th) th = 1;
    }
    left = (size - tw) / 2;
    top = (size - th) / 2;
    for (y = 0; y < th; y++) {
        for (x = 0; x < tw; x++)
            dst[(top + y) * size + left + x] =
                tw == x1 && th == y1 ? src[y * w + x] : average(src, w, x1, y1, x, y, tw, th);
    }
}

void image_enlarge(const Argb *src, int n, Argb *dst, int size)
{
    int factor = size / n, edge = (size - n * factor) / 2, x, y;

    memset(dst, 0, sizeof *dst * size * size);
    for (y = 0; y < n * factor; y++) {
        for (x = 0; x < n * factor; x++)
            dst[(edge + y) * size + edge + x] = src[y / factor * n + x / factor];
    }
}

void image_mix(Argb *above, const Argb *below, long count, int percent)
{
    unsigned char upper[256], lower[256];
    int i;

    /* tables instead of multiplications for each pixel; one is rounded down and
       the other one up, so that a colour mixed with itself stays the same */
    for (i = 0; i < 256; i++) {
        upper[i] = i * percent / 100;
        lower[i] = (i * (100 - percent) + 99) / 100;
    }
    for (; count > 0; count--, above++, below++) {
        Argb a = *above, b = *below;

        *above = 255U << 24 | (Argb)(upper[(a >> 16) & 255] + lower[(b >> 16) & 255]) << 16 |
                 (Argb)(upper[(a >> 8) & 255] + lower[(b >> 8) & 255]) << 8 |
                 (Argb)(upper[a & 255] + lower[b & 255]);
    }
}

Argb image_over(Argb below, Argb above)
{
    unsigned int a = ALPHA(above), i;
    Argb out = 255U << 24;

    if (a == 255) return above;
    if (!a) return below | 255U << 24;
    for (i = 0; i < 24; i += 8)
        out |= ((((above >> i) & 255) * a + ((below >> i) & 255) * (255 - a) + 127) / 255) << i;
    return out;
}
