/**
 * @file netpics.c
 * @brief The pictures of NetStatus (portable).
 */
#include <stddef.h>

#include "netpics.h"

#define MARK_SIZE 7     /**< width and height of a mark, in the lower right corner */

/** Two computers: k outline, s screen, l bright line on it. */
static const char *const computers[PICTURE_SIZE] = {
    "......kkkkkkkkkk",
    "......klllllllsk",
    "......kssssssssk",
    "......kssssssssk",
    "......kssssssssk",
    "kkkkkkkkkkkssssk",
    "kllllllllskssssk",
    "kssssssssskkkkkk",
    "kssssssssskkk...",
    "ksssssssssk.....",
    "ksssssssssk.....",
    "ksssssssssk.....",
    "kkkkkkkkkkk.....",
    "....kkk.........",
    "..kkkkkkk.......",
    "................"
};

/** The marks: k outline, m colour of the mark; NULL for none. */
static const char *const marks[NET_STATES][MARK_SIZE] = {
    { NULL },                                                                           /* NET_NOSTACK */
    { "mm...mm", "mmm.mmm", ".mmmmm.", "..mmm..", ".mmmmm.", "mmm.mmm", "mm...mm" },    /* NET_DOWN */
    { ".kkkkk.", "kmmmmmk", "kmmmmmk", "kmmmmmk", "kmmmmmk", "kmmmmmk", ".kkkkk." },    /* NET_UP */
    { ".kkkkk.", "kmmmmmk", "kmmmmmk", "kmmmmmk", "kmmmmmk", "kmmmmmk", ".kkkkk." }     /* NET_UNKNOWN */
};

/** Colours of a state. */
static const struct {
    unsigned int screen;   /**< the screens */
    unsigned int light;    /**< the bright line */
    unsigned int mark;     /**< the mark */
} colours[NET_STATES] = {
    { 0xFFB0B0B0U, 0xFFD0D0D0U, 0 },
    { 0xFF808890U, 0xFFA8B0B8U, 0xFFD82020U },
    { 0xFF3C78D8U, 0xFF9CC4FFU, 0xFF30B040U },
    { 0xFF3C78D8U, 0xFF9CC4FFU, 0xFFF0C020U }
};

void net_picture(NetState state, unsigned int *pixels)
{
    const int first = PICTURE_SIZE - MARK_SIZE;
    int x, y;

    for (y = 0; y < PICTURE_SIZE; y++) {
        for (x = 0; x < PICTURE_SIZE; x++) {
            char c = computers[y][x];
            char m = marks[state][0] && x >= first && y >= first ?
                     marks[state][y - first][x - first] : '.';

            if (m != '.') c = m;
            *pixels++ = c == 'k' ? 0xFF202020U : c == 's' ? colours[state].screen :
                        c == 'l' ? colours[state].light : c == 'm' ? colours[state].mark : 0;
        }
    }
}
