/**
 * @file faces.c
 * @brief Pictures of the clocks (portable).
 */
#include "faces.h"

#define TURN   240          /**< a full turn; an hour and a minute are whole parts of it */

/**
 * @brief The angle of a pixel.
 * @param dx Its distance to the right of the centre, in half pixels, odd.
 * @param dy Its distance upwards, the same way.
 * @return 0 to #TURN - 1.
 */
static int angle(int dx, int dy)
{
    int turned = 0, steep, ratio, part;

    /* turn it back into the first quarter */
    while (dx < 0 || dy < 0) {
        int old = dx;

        dx = -dy;
        dy = old;
        turned += TURN / 4;
    }
    /* the arc tangent, by a formula that is exact enough: the eighth of a turn next to an axis */
    steep = dx > dy;
    ratio = steep ? dy * 256 / dx : dx * 256 / dy;
    part = ratio * (TURN / 8 * 256 + 10 * (256 - ratio)) / 65536;
    return turned + (steep ? TURN / 4 - part : part);
}

const FaceColours face_colours = { 0xFF101018, 0xFF505060, 0xFFFFD040, 0xFF60D0FF };

/** Radii of the rings in half pixels, squared: a pixel belongs to one if it is beyond from, up to to. */
typedef struct Rings {
    int outer_from; /**< the minutes */
    int outer_to;   /**< the minutes */
    int inner_from; /**< the hours */
    int inner_to;   /**< the hours */
} Rings;

void face_polar(int hour, int minute, const FaceColours *c, int size, unsigned int *out)
{
    static const Rings rings[] = { { 100, 220, 10, 64 }, { 240, 500, 26, 156 }, { 440, 900, 50, 290 } };
    const Rings *r = &rings[size < 24 ? 0 : size < 32 ? 1 : 2];
    int hours = (hour % 12 * 60 + minute) / 3, minutes = minute * 4;
    int x, y;

    for (y = 0; y < size; y++) {
        for (x = 0; x < size; x++) {
            int dx = 2 * x + 1 - size, dy = size - 1 - 2 * y;
            int d = dx * dx + dy * dy;      /* squared distance in half pixels */

            *out = d <= size * size ? c->ground : 0;
            if (d > r->outer_from && d <= r->outer_to) *out = angle(dx, dy) < minutes ? c->minutes : c->off;
            if (d > r->inner_from && d <= r->inner_to) *out = angle(dx, dy) < hours ? c->hours : c->off;
            out++;
        }
    }
}

void face_binary(int hour, int minute, const FaceColours *c, int size, unsigned int *out)
{
    static const char dots[4] = { 2, 4, 3, 4 };     /* as many as the digit can need */
    int dot_size = size < 24 ? 3 : size < 32 ? 4 : 6, step = dot_size + 1;
    int margin = size < 24 ? 0 : 2;     /* there is no room for one in the smallest picture */
    int digit[4], column, dot, i, k;

    digit[0] = hour / 10;
    digit[1] = hour % 10;
    digit[2] = minute / 10;
    digit[3] = minute % 10;
    for (i = 0; i < size * size; i++) out[i] = c->ground;
    for (column = 0; column < 4; column++) {
        for (dot = 0; dot < dots[column]; dot++) {
            unsigned int colour = !(digit[column] >> dot & 1) ? c->off :
                               column < 2 ? c->hours : c->minutes;
            /* the pairs are a bit apart */
            unsigned int *p = out + (size - margin - dot_size - step * dot) * size + margin +
                              step * column + column / 2;

            for (i = 0; i < dot_size; i++, p += size) {
                for (k = 0; k < dot_size; k++) {
                    /* large ones are round */
                    if (dot_size < 6 || (i > 0 && i < dot_size - 1) || (k > 0 && k < dot_size - 1)) p[k] = colour;
                }
            }
        }
    }
}
