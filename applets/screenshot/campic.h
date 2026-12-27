/**
 * @file campic.h
 * @brief The picture of Screenshot (portable).
 */
#ifndef CAMPIC_H
#define CAMPIC_H

/** What the lamp of the camera shows. */
enum CameraLamp {
    CAMERA_OFF,         /**< nothing: dark */
    CAMERA_WAITING,     /**< a picture will be taken: yellow */
    CAMERA_SAVED,       /**< it was saved: green */
    CAMERA_FAILED       /**< it was not: red */
};

/**
 * @brief Draw a camera.
 * @param lamp enum CameraLamp.
 * @param size Width and height: 16, 24 or 32.
 * @param[out] pixels size * size pixels 0xAARRGGBB, opaque or 0.
 */
void camera_picture(int lamp, int size, unsigned int *pixels);

#endif
