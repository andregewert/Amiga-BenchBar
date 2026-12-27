/**
 * @file about.h
 * @brief The page "About" of BenchBarPrefs: icon, name, version, copyright.
 *
 * Looks like the About window of TinyDev and Kickdown.
 */
#ifndef ABOUT_H
#define ABOUT_H

#include <exec/types.h>
#include <intuition/classusr.h>

/**
 * @brief Get fonts, colours and icon for the default public screen.
 *
 * What is missing is left out. The screen stays locked until about_close().
 *
 * @param version The version to show.
 */
void about_open(const char *version);

/**
 * @brief Make the gadget that shows the contents, after about_open().
 * @return The gadget or NULL.
 */
Object *about_gadget(void);

/** @brief Free everything; the gadget must not exist any more. */
void about_close(void);

#endif
