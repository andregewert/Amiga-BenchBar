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
 * @brief Correct a classic icon that was drawn for pixels twice as high as wide.
 *
 * That is how they look on a PAL or NTSC screen with 640 pixels per line and
 * no interlace. The file does not tell it, so the motif has to: if it is at
 * least 1.6 times as wide as high, every line is doubled.
 *
 * @param pix The pixels, with room for 2 * h lines.
 * @param w Their width.
 * @param h Their height.
 * @return The new height, h or 2 * h.
 */
int image_square_pixels(Argb *pix, int w, int h);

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
 * @brief Put a small square picture into a larger square.
 *
 * It is enlarged by a whole number, so that its pixels stay sharp, and centred.
 *
 * @param src The picture, n * n pixels.
 * @param n Its width and height.
 * @param[out] dst The result, size * size pixels.
 * @param size Width and height of the square, not less than n.
 */
void image_enlarge(const Argb *src, int n, Argb *dst, int size);

/**
 * @brief Mix two opaque pictures.
 * @param[in,out] above The upper picture, becomes the mixture.
 * @param below The lower one.
 * @param count Number of pixels.
 * @param percent How opaque the upper one is, 0 to 100.
 */
void image_mix(Argb *above, const Argb *below, long count, int percent);

/**
 * @brief Draw a pixel over another one.
 * @param below The opaque pixel below.
 * @param above The pixel to draw.
 * @return The opaque mixture.
 */
Argb image_over(Argb below, Argb above);

#endif
