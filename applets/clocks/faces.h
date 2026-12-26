/**
 * @file faces.h
 * @brief Pictures of the clocks (portable).
 */
#ifndef FACES_H
#define FACES_H

#define FACE_SIZE 16    /**< width and height, as BAR_SYMBOL_SIZE */

/** The colours of a clock, pixels 0xAARRGGBB, 0 is transparent. */
typedef struct FaceColours {
    unsigned int ground;    /**< ground and outline */
    unsigned int off;       /**< parts of the rings and dots that are off */
    unsigned int hours;     /**< the hours */
    unsigned int minutes;   /**< the minutes */
} FaceColours;

/**
 * The standard colours. A symbol is so small that the lit parts have to be
 * much brighter than the others: a medium blue cannot be told from the ground.
 */
extern const FaceColours face_colours;

/**
 * @brief Draw a clock of two rings that fill clockwise from the top.
 *
 * The outer one shows the minutes of the hour, the inner one the hours of the
 * half day, with its minutes.
 *
 * @param hour The hour, 0 to 23.
 * @param minute The minute.
 * @param c The colours.
 * @param[out] out #FACE_SIZE lines of as many pixels 0xAARRGGBB, 0 is transparent.
 */
void face_polar(int hour, int minute, const FaceColours *c, unsigned int *out);

/**
 * @brief Draw a clock of four columns of dots, one for each digit of HH:MM.
 *
 * From the bottom to the top the dots count 1, 2, 4 and 8. Those that a digit
 * never needs are left out.
 *
 * @param hour The hour, 0 to 23.
 * @param minute The minute.
 * @param c The colours.
 * @param[out] out See face_polar().
 */
void face_binary(int hour, int minute, const FaceColours *c, unsigned int *out);

#endif
