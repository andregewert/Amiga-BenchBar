/**
 * @file motifs.h
 * @brief Built-in icons of the start menu and the bar (portable).
 *
 * Each one is drawn in 16, 24 and 32 pixels, the sizes that themes can choose.
 */
#ifndef MOTIFS_H
#define MOTIFS_H

#include "image.h"

#define MOTIF_SIZE 16   /**< width and height of a motif */

/** The motifs. */
enum Motif {
    MOTIF_START,        /**< the start button: a power symbol */
    MOTIF_WINDOW,       /**< windows and applications without an icon */
    /* the submenus, in the order of enum MenuCategory */
    MOTIF_UTILITY,      /**< a pocket calculator */
    MOTIF_DEVELOPMENT,  /**< a hammer */
    MOTIF_EDUCATION,    /**< a mortarboard */
    MOTIF_GAME,         /**< a joystick */
    MOTIF_GRAPHICS,     /**< a palette */
    MOTIF_NETWORK,      /**< a globe */
    MOTIF_OFFICE,       /**< a document */
    MOTIF_SCIENCE,      /**< a flask */
    MOTIF_MEDIA,        /**< notes */
    MOTIF_SYSTEM,       /**< a chip */
    MOTIF_CATSETTINGS,  /**< sliders */
    MOTIF_OTHER,        /**< a drawer */
    /* the fixed commands, in the order of enum MenuAction */
    MOTIF_RUN,          /**< a Shell window */
    MOTIF_SETTINGS,     /**< a cog wheel */
    MOTIF_RESTART,      /**< a round arrow */
    MOTIF_COUNT         /**< their number */
};

/**
 * @brief The pixels of a motif.
 * @param motif The motif, enum Motif.
 * @param[out] out The pixels, #MOTIF_SIZE * #MOTIF_SIZE; most are opaque or 0.
 */
void motif_pixels(int motif, Argb *out);

/**
 * @brief The pixels of a motif in one of the larger sizes it was drawn in.
 * @param motif The motif, enum Motif.
 * @param size Width and height.
 * @param[out] out The pixels, size * size, opaque or 0.
 * @return 0 if the size is neither 24 nor 32; use image_enlarge() then.
 */
int motif_large(int motif, int size, Argb *out);

#endif
