/**
 * @file ilbm.h
 * @brief Write pictures as IFF ILBM, line by line (portable).
 *
 * Up to 8 planes there is a palette; pictures with 24 planes have their colours
 * in the pixels. The lines are compressed with ByteRun1.
 *
 * The size of the compressed picture is only known at the end. So a file gets a
 * provisional header first, which is replaced by the final one of the same length.
 */
#ifndef ILBM_H
#define ILBM_H

#define ILBM_WIDTH_MAX  8192    /**< widest picture, in pixels */
#define ILBM_HEADER_MAX 840     /**< longest header */

/** Room for a compressed line of a picture with this width and number of planes. */
#define ILBM_ROW_MAX(width, depth) ((long)(depth) * (((width) + 15) / 16 * 2 + (width) / 1024 + 2))

/** A picture. */
typedef struct IlbmInfo {
    long width;                     /**< width in pixels, up to ILBM_WIDTH_MAX */
    long height;                    /**< height in pixels */
    int depth;                      /**< planes: 1 to 8, or 24 */
    int x_aspect;                   /**< width of a pixel in relation to y_aspect, 1 to 255 */
    int y_aspect;                   /**< its height */
    unsigned int mode;              /**< display mode of the Amiga (CAMG), 0 to leave it out */
    const unsigned char *palette;   /**< red, green, blue of all colours; not used with 24 planes */
} IlbmInfo;

/**
 * @brief Make the header: everything before the lines.
 * @param info The picture.
 * @param body Length of all compressed lines, 0 if not known yet.
 * @param[out] out Room for ILBM_HEADER_MAX bytes.
 * @return Its length, which does not depend on body.
 */
long ilbm_header(const IlbmInfo *info, long body, unsigned char *out);

/**
 * @brief Compress a line.
 *
 * If the length of all lines is odd in the end, a zero byte has to follow them.
 *
 * @param info The picture.
 * @param pixels A byte for each pixel, or three (red, green, blue) with 24 planes.
 * @param[out] out Room for ILBM_ROW_MAX() bytes.
 * @return The length.
 */
long ilbm_row(const IlbmInfo *info, const unsigned char *pixels, unsigned char *out);

#endif
