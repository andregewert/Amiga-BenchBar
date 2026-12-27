/**
 * @file notepic.h
 * @brief The picture of Notes (portable).
 */
#ifndef NOTEPIC_H
#define NOTEPIC_H

/**
 * @brief Draw a yellow note with a folded corner.
 * @param written Whether there is something on it.
 * @param size Width and height: 16, 24 or 32.
 * @param[out] pixels size * size pixels 0xAARRGGBB, opaque or 0.
 */
void note_picture(int written, int size, unsigned int *pixels);

#endif
