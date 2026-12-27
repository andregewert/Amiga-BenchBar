/**
 * @file campic.c
 * @brief The picture of Screenshot (portable).
 */
#include "campic.h"

#define OUTLINE 0xFF202020U     /**< the outline */
#define BODY    0xFF8890A8U     /**< the case */
#define LIGHT   0xFFC8D0E0U     /**< its upper edge */
#define RING    0xFFF0F0F0U     /**< around the lens */
#define LENS    0xFF3060B0U     /**< the lens */
#define GLINT   0xFFA0D0FFU     /**< light on it */

/** Colours of the lamp, see enum CameraLamp. */
static const unsigned int lamps[] = { 0xFF505868U, 0xFFFFD830U, 0xFF40E050U, 0xFFFF4030U };

/**
 * @brief The colour of a pixel of a rectangle with an outline and cut corners.
 * @param x Column in it.
 * @param y Line in it.
 * @param w Its width.
 * @param h Its height.
 * @return The colour, 0 outside.
 */
static unsigned int plate(int x, int y, int w, int h)
{
    int edge_x = !x || x == w - 1, edge_y = !y || y == h - 1;

    if (x < 0 || y < 0 || x >= w || y >= h || (edge_x && edge_y)) return 0;
    return edge_x || edge_y ? OUTLINE : y == 1 ? LIGHT : BODY;
}

void camera_picture(int lamp, int size, unsigned int *pixels)
{
    int unit = size / 8;                        /* 2, 3 or 4 */
    int top = 2 * unit, height = size - top - unit;
    int hump = 3 * unit + 1, left = (size - hump) / 2 - (size > 16 ? 1 : 0);
    int radius = 4 * unit + (size > 16 ? 1 : 0);        /* in halves of a pixel, like the distances */
    int cx = size - 1, cy = 2 * top + height;
    int x, y;

    for (y = 0; y < size; y++) {
        for (x = 0; x < size; x++) {
            int dx = 2 * x - cx, dy = 2 * y - cy, d = dx * dx + dy * dy;
            unsigned int c = plate(x, y - top, size, height);

            /* the finder on top; its lower edge is open */
            if (y <= top && x >= left && x < left + hump) {
                unsigned int f = plate(x - left, y - unit + 1, hump, size);

                if (f) c = f;
            }
            if (d <= (radius + 2) * (radius + 2)) c = d > radius * radius ? OUTLINE : RING;
            if (d <= (radius - unit) * (radius - unit)) c = dx < 0 && dy < 0 && dx + dy < -unit ? GLINT : LENS;
            /* the lamp, at the upper right */
            if (x >= size - 1 - unit - unit / 2 && x < size - 1 - unit / 2 && y > top + 1 && y <= top + 1 + unit)
                c = lamps[lamp];
            *pixels++ = c;
        }
    }
}
