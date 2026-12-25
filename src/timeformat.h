/**
 * @file timeformat.h
 * @brief Time formats of locale.library without seconds (portable).
 */
#ifndef TIMEFORMAT_H
#define TIMEFORMAT_H

/**
 * @brief Copy a template of FormatDate() without its seconds.
 *
 * The clock only changes with the minute, but also the short time format of
 * a locale may have seconds. The separator before them is left out, too:
 * "%H:%M:%S" becomes "%H:%M". %T, %X and %r are replaced by what they stand
 * for.
 *
 * @param format The template.
 * @param[out] out The new template, cut if the buffer is too small.
 * @param size Size of the buffer, at least 1.
 */
void timeformat_no_seconds(const char *format, char *out, int size);

#endif
