/**
 * @file bubble.h
 * @brief The picture of HeraldCenter, and the answer it depends on (portable).
 */
#ifndef BUBBLE_H
#define BUBBLE_H

#define BUBBLE_OFF (-1)     /**< instead of a number: Herald is not running */

/**
 * @brief Read the number of unread messages from the answer of Herald.
 * @param text The answer.
 * @return The number, 0 if it is none (an error is reported as a text).
 */
int bubble_number(const char *text);

/**
 * @brief Draw the speech bubble.
 *
 * With unread messages it is coloured and shows their number, up to "9+".
 * Otherwise it is white with three dots, or grey and empty without Herald.
 *
 * @param unread The number of unread messages, or #BUBBLE_OFF.
 * @param size Width and height: 16, 24 or 32.
 * @param[out] pixels size * size pixels 0xAARRGGBB, opaque or 0.
 */
void bubble_picture(int unread, int size, unsigned int *pixels);

#endif
