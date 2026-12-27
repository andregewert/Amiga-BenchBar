/**
 * @file clippic.h
 * @brief The picture of ClipHistory (portable).
 */
#ifndef CLIPPIC_H
#define CLIPPIC_H

/**
 * @brief Draw a clipboard with a sheet of paper.
 * @param written Whether there is something on the paper.
 * @param size Width and height: 16, 24 or 32.
 * @param[out] pixels size * size pixels 0xAARRGGBB, opaque or 0.
 */
void clip_picture(int written, int size, unsigned int *pixels);

#endif
