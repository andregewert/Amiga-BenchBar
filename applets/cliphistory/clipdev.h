/**
 * @file clipdev.h
 * @brief The clipboard of the system: notice changes, read and write texts.
 *
 * clipboard.device calls a hook after each change, also after one by this
 * program. The hook only sets a signal, as it runs in a foreign task.
 *
 * A program may also just announce a text (CBD_POST) and supply it when it is
 * needed. Reading would force it to do so, and would wait for it, so this is
 * not reported; the text is noticed once somebody pastes it.
 */
#ifndef CLIPDEV_H
#define CLIPDEV_H

#include <exec/types.h>

/**
 * @brief Open the clipboard and watch it.
 * @return FALSE if that is not possible.
 */
BOOL clipdev_open(void);

/** @brief Stop watching and close the clipboard, also after a failure. */
void clipdev_close(void);

/**
 * @brief The signal that announces changes.
 * @return The signal mask, 0 if the clipboard is not open.
 */
ULONG clipdev_signal(void);

/**
 * @brief Ask whether there may be something new.
 * @return TRUE at the first call and after each change, once.
 */
BOOL clipdev_changed(void);

/**
 * @brief Read the text in the clipboard.
 * @param[out] length Its length.
 * @return The text, to be freed with FreeVec(), or NULL if there is no text, a
 *         very long one, or not enough memory.
 */
char *clipdev_read(LONG *length);

/**
 * @brief Write a text into the clipboard. This is reported as a change, too.
 * @param text The text.
 * @param length Its length.
 * @return FALSE on failure.
 */
BOOL clipdev_write(const char *text, LONG length);

#endif
