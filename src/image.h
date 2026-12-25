/**
 * @file image.h
 * @brief Pictures with 32 bits per pixel: scaling and mixing (portable).
 */
#ifndef IMAGE_H
#define IMAGE_H

/** A pixel: alpha (255 is opaque), red, green, blue, from the highest byte on. */
typedef unsigned int Argb;

#define IMAGE_MAX 1024  /**< largest width and height for image_fit() */

/**
 * @brief Fit a picture into a square.
 *
 * Transparent edges are cut off first, so that small motifs do not become
 * tiny. Large pictures are scaled down (average of the covered area), small
 * ones keep their size. The result is centred, the rest is transparent.
 *
 * @param src The picture, without padding between the lines.
 * @param w Its width, up to #IMAGE_MAX.
 * @param h Its height, up to #IMAGE_MAX.
 * @param[out] dst The result, size * size pixels.
 * @param size Width and height of the square.
 */
void image_fit(const Argb *src, int w, int h, Argb *dst, int size);

/**
 * @brief Draw a pixel over another one.
 * @param below The opaque pixel below.
 * @param above The pixel to draw.
 * @return The opaque mixture.
 */
Argb image_over(Argb below, Argb above);

#endif
