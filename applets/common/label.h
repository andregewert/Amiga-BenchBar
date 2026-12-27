/**
 * @file label.h
 * @brief The beginning of a text in one line, for menus and hints (portable).
 */
#ifndef LABEL_H
#define LABEL_H

/**
 * @brief Make a label: the beginning of the text in one line.
 *
 * Each run of blanks, line ends and other control characters becomes one
 * space. "..." at the end shows that there is more.
 *
 * @param text The text.
 * @param length Its length.
 * @param[out] label The label.
 * @param size Room for it, at least 5.
 * @return 0 if nothing of the text is visible.
 */
int label_make(const char *text, long length, char *label, int size);

#endif
