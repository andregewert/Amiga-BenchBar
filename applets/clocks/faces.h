/**
 * @file faces.h
 * @brief Pictures of the clocks (portable).
 */
#ifndef FACES_H
#define FACES_H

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
 * @param size Width and height: 16, 24 or 32.
 * @param[out] out As many lines of as many pixels 0xAARRGGBB, 0 is transparent.
 */
void face_polar(int hour, int minute, const FaceColours *c, int size, unsigned int *out);

/**
 * @brief Draw a clock of four columns of dots, one for each digit of HH:MM.
 *
 * From the bottom to the top the dots count 1, 2, 4 and 8. Those that a digit
 * never needs are left out.
 *
 * @param hour The hour, 0 to 23.
 * @param minute The minute.
 * @param c The colours.
 * @param size See face_polar().
 * @param[out] out See face_polar().
 */
void face_binary(int hour, int minute, const FaceColours *c, int size, unsigned int *out);

#endif
