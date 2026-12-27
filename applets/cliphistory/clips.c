/**
 * @file clips.c
 * @brief The copied texts of ClipHistory, and their form in the clipboard (portable).
 */
#include <string.h>

#include "clips.h"

/**
 * @brief Read a number of an IFF file.
 * @param p Its four bytes.
 * @return The number.
 */
static unsigned long get_long(const char *p)
{
    const unsigned char *b = (const unsigned char *)p;

    return (unsigned long)b[0] << 24 | (unsigned long)b[1] << 16 | (unsigned long)b[2] << 8 | b[3];
}

/**
 * @brief Write a name and a number of an IFF file.
 * @param[out] p Room for eight bytes.
 * @param name The name.
 * @param n The number.
 */
static void put_chunk(char *p, const char *name, unsigned long n)
{
    memcpy(p, name, 4);
    p[4] = (char)(n >> 24 & 255);
    p[5] = (char)(n >> 16 & 255);
    p[6] = (char)(n >> 8 & 255);
    p[7] = (char)(n & 255);
}

long clip_follows(const unsigned char *header)
{
    const char *h = (const char *)header;
    unsigned long size = get_long(h + 4);

    if (memcmp(h, "FORM", 4) || memcmp(h + 8, "FTXT", 4) || size < 4 || size > CLIP_BYTES) return -1;
    return (long)size - 4;
}

long clip_unpack(char *data, long size)
{
    long at = 0, length = 0;

    while (size - at > 8) {
        unsigned long chunk = get_long(data + at + 4);
        int text = !memcmp(data + at, "CHRS", 4);

        at += 8;
        if (chunk > (unsigned long)(size - at)) chunk = size - at;
        if (text) {
            memmove(data + length, data + at, chunk);
            length += chunk;
        }
        at += chunk + (chunk & 1);
    }
    return length;
}

long clip_size(long length)
{
    return CLIP_HEADER + 8 + length + (length & 1);
}

void clip_pack(const char *text, long length, char *file)
{
    long size = clip_size(length);

    file[size - 1] = 0;     /* the pad byte, if there is one */
    put_chunk(file, "FORM", size - 8);
    memcpy(file + 8, "FTXT", 4);
    put_chunk(file + CLIP_HEADER, "CHRS", length);
    memcpy(file + CLIP_HEADER + 8, text, length);
}

/**
 * @brief Test whether a character is shown as a space.
 * @param c The character, ISO-8859-1.
 * @return Non-zero for blanks and control characters.
 */
static int is_blank(char c)
{
    unsigned char u = (unsigned char)c;

    return u <= ' ' || (u >= 0x7F && u <= 0xA0);
}

int clip_label(const char *text, long length, char *label)
{
    int n = 0, space = 0;
    long i;

    for (i = 0; i < length; i++) {
        if (is_blank(text[i])) {
            space = n > 0;
            continue;
        }
        if (n + space >= CLIP_LABEL - 1) {
            /* full, and there is more */
            n = CLIP_LABEL - 4;
            while (label[n - 1] == ' ') n--;
            memcpy(label + n, "...", 3);
            n += 3;
            break;
        }
        if (space) label[n++] = ' ';
        label[n++] = text[i];
        space = 0;
    }
    label[n] = 0;
    return n > 0;
}

char *clips_add(Clips *c, char *text, long length)
{
    char label[CLIP_LABEL], *old = NULL;
    Clip clip;
    int i;

    if (!clip_label(text, length, label)) return text;
    for (i = 0; i < c->count; i++) {
        if (c->clip[i].length == length && !memcmp(c->clip[i].text, text, length)) break;
    }
    if (i < c->count) {
        clip = c->clip[i];
        old = text;
    } else {
        if (c->count == CLIPS_MAX) old = clips_drop(c);
        i = c->count++;
        clip.number = ++c->last;
        clip.text = text;
        clip.length = length;
        strcpy(clip.label, label);
    }
    memmove(&c->clip[1], &c->clip[0], i * sizeof *c->clip);
    c->clip[0] = clip;
    return old;
}

const Clip *clips_find(const Clips *c, unsigned long number)
{
    int i;

    for (i = 0; i < c->count; i++) {
        if (c->clip[i].number == number) return &c->clip[i];
    }
    return NULL;
}

char *clips_drop(Clips *c)
{
    return c->count ? c->clip[--c->count].text : NULL;
}
