/**
 * @file colour.h
 * @brief Colours in the options of applets (portable).
 */
#ifndef COLOUR_H
#define COLOUR_H

/**
 * @brief Read a colour, written as in the themes of BenchBar.
 * @param text \#RRGGBB, with or without the first character, or "none".
 * @param[out] colour The pixel 0xFFRRGGBB, 0 (transparent) for "none"; stays
 *                    if the text is something else.
 * @return 0 if it is something else.
 */
int colour_parse(const char *text, unsigned int *colour);

#endif
