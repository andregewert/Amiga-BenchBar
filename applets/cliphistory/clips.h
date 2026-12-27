/**
 * @file clips.h
 * @brief The copied texts of ClipHistory, and their form in the clipboard (portable).
 *
 * In the clipboard a text is an IFF file: "FORM", its size, "FTXT", then chunks
 * of which "CHRS" holds the characters. There may be several of them, and
 * others in between, e.g. for fonts; they are left out.
 */
#ifndef CLIPS_H
#define CLIPS_H

#define CLIPS_MAX   6       /**< most texts that are kept */
#define CLIP_LABEL  40      /**< room for a label, see BAR_LABEL_SIZE */
#define CLIP_BYTES  32768L  /**< longest file whose text is kept */
#define CLIP_HEADER 12      /**< bytes before the first chunk */

/** A copied text. */
typedef struct Clip {
    unsigned long number;       /**< identifies it, from 1 on, never used again */
    char *text;                 /**< its characters, not terminated */
    long length;                /**< their number */
    char label[CLIP_LABEL];     /**< how it is shown, see clip_label() */
} Clip;

/** The texts, the newest first. All 0 at the start. */
typedef struct Clips {
    int count;                  /**< their number */
    unsigned long last;         /**< the number that was given last */
    Clip clip[CLIPS_MAX];       /**< the texts */
} Clips;

/**
 * @brief Look at the beginning of the clipboard.
 * @param header Its first #CLIP_HEADER bytes.
 * @return The number of bytes that follow, or -1 if it is not a text, or one
 *         that is longer than #CLIP_BYTES.
 */
long clip_follows(const unsigned char *header);

/**
 * @brief Get the text out of what follows the header.
 * @param[in,out] data These bytes; the text replaces them.
 * @param size Their number; less than announced if the file is damaged.
 * @return The length of the text, 0 if there is none.
 */
long clip_unpack(char *data, long size);

/**
 * @brief The size of the file for a text.
 * @param length The length of the text.
 * @return The size for clip_pack().
 */
long clip_size(long length);

/**
 * @brief Make the file for a text.
 * @param text The text.
 * @param length Its length.
 * @param[out] file Room for clip_size() bytes.
 */
void clip_pack(const char *text, long length, char *file);

/**
 * @brief Make a label: the beginning of the text in one line.
 *
 * Each run of blanks, line ends and other control characters becomes one
 * space. "..." at the end shows that there is more.
 *
 * @param text The text.
 * @param length Its length.
 * @param[out] label Room for #CLIP_LABEL characters.
 * @return 0 if nothing of the text is visible.
 */
int clip_label(const char *text, long length, char *label);

/**
 * @brief Add a text as the newest one. One that is there already moves to the front.
 * @param c The texts.
 * @param text The text; belongs to the list from now on.
 * @param length Its length.
 * @return A text that is not needed any more, to be freed by the caller: the
 *         oldest one, or the given one if it is there already or not visible; or NULL.
 */
char *clips_add(Clips *c, char *text, long length);

/**
 * @brief Find a text.
 * @param c The texts.
 * @param number Its number.
 * @return The text, or NULL if it is gone.
 */
const Clip *clips_find(const Clips *c, unsigned long number);

/**
 * @brief Remove the oldest text.
 * @param c The texts.
 * @return The text, to be freed by the caller, or NULL if there is none.
 */
char *clips_drop(Clips *c);

#endif
