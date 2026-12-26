/**
 * @file faces.c
 * @brief Pictures of the clocks (portable).
 */
#include "faces.h"

#define TURN   240          /**< a full turn; an hour and a minute are whole parts of it */

/**
 * The angle of the pixels in the quarter to the upper right of the centre,
 * in parts of #TURN clockwise from the top: the first index goes up, the
 * second one to the right. The other quarters are the same, turned.
 */
static const unsigned char angles[FACE_SIZE / 2][FACE_SIZE / 2] = {
    { 30, 48, 52, 55, 56, 57, 57, 57 },
    { 12, 30, 39, 45, 48, 50, 51, 52 },
    {  8, 21, 30, 36, 41, 44, 46, 48 },
    {  5, 15, 24, 30, 35, 38, 41, 43 },
    {  4, 12, 19, 25, 30, 34, 37, 39 },
    {  3, 10, 16, 22, 26, 30, 33, 36 },
    {  3,  9, 14, 19, 23, 27, 30, 33 },
    {  3,  8, 12, 17, 21, 24, 27, 30 }
};

/**
 * @brief The angle of a pixel.
 * @param dx Its distance to the right of the centre, in half pixels, odd.
 * @param dy Its distance upwards, the same way.
 * @return 0 to #TURN - 1.
 */
static int angle(int dx, int dy)
{
    int turned = 0;

    /* turn it back into the first quarter */
    while (dx < 0 || dy < 0) {
        int old = dx;

        dx = -dy;
        dy = old;
        turned += TURN / 4;
    }
    return turned + angles[dy / 2][dx / 2];
}

const FaceColours face_colours = { 0xFF101018, 0xFF505060, 0xFFFFD040, 0xFF60D0FF };

void face_polar(int hour, int minute, const FaceColours *c, unsigned int *out)
{
    int hours = (hour % 12 * 60 + minute) / 3, minutes = minute * 4;
    int x, y;

    for (y = 0; y < FACE_SIZE; y++) {
        for (x = 0; x < FACE_SIZE; x++) {
            int dx = 2 * x + 1 - FACE_SIZE, dy = FACE_SIZE - 1 - 2 * y;
            int d = dx * dx + dy * dy;      /* squared distance in half pixels */

            *out = d <= 256 ? c->ground : 0;
            if (d > 100 && d <= 220) *out = angle(dx, dy) < minutes ? c->minutes : c->off;
            if (d > 10 && d <= 64) *out = angle(dx, dy) < hours ? c->hours : c->off;
            out++;
        }
    }
}

void face_binary(int hour, int minute, const FaceColours *c, unsigned int *out)
{
    static const char dots[4] = { 2, 4, 3, 4 };     /* as many as the digit can need */
    int digit[4], column, dot, i;

    digit[0] = hour / 10;
    digit[1] = hour % 10;
    digit[2] = minute / 10;
    digit[3] = minute % 10;
    for (i = 0; i < FACE_SIZE * FACE_SIZE; i++) out[i] = c->ground;
    for (column = 0; column < 4; column++) {
        for (dot = 0; dot < dots[column]; dot++) {
            unsigned int colour = !(digit[column] >> dot & 1) ? c->off :
                               column < 2 ? c->hours : c->minutes;
            /* the pairs are a bit apart */
            unsigned int *p = out + (FACE_SIZE - 3 - 4 * dot) * FACE_SIZE + 4 * column + column / 2;

            for (i = 0; i < 3; i++, p += FACE_SIZE) p[0] = p[1] = p[2] = colour;
        }
    }
}
