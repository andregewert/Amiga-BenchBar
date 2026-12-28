/**
 * @file meter.h
 * @brief Picture and text of SysMeter (portable).
 */
#ifndef METER_H
#define METER_H

#define METER_HIGH 85       /**< from this load on (percent) its bar has another colour */

/** What is shown. */
typedef struct MeterValues {
    int cpu;                    /**< load of the CPU (percent) */
    unsigned long chip_free;    /**< free chip memory (KB) */
    unsigned long chip_total;   /**< all of it (KB) */
    unsigned long fast_free;    /**< free fast memory (KB) */
    unsigned long fast_total;   /**< all of it (KB), 0 if there is none */
} MeterValues;

/** The colours, pixels 0xAARRGGBB, 0 is transparent. */
typedef struct MeterColours {
    unsigned int cpu;       /**< the load */
    unsigned int high;      /**< the load from #METER_HIGH on */
    unsigned int chip;      /**< used chip memory */
    unsigned int fast;      /**< used fast memory */
    unsigned int off;       /**< the rest of the bars */
    unsigned int ground;    /**< frame and gaps */
} MeterColours;

/** The standard colours, bright enough for the small symbol. */
extern const MeterColours meter_colours;

/** How to write large numbers, as in struct Locale. */
typedef struct MeterNumbers {
    const char *separator;          /**< between two groups of digits */
    const unsigned char *groups;    /**< their sizes from the right; 0: like the one before, 255: no more */
} MeterNumbers;

/**
 * @brief Draw the bars: CPU, used chip memory, used fast memory.
 *
 * Without fast memory there are only two, which are wider.
 *
 * @param v The values.
 * @param c The colours.
 * @param size Width and height: 16, 24 or 32.
 * @param[out] out As many lines of as many pixels.
 */
void meter_draw(const MeterValues *v, const MeterColours *c, int size, unsigned int *out);

/**
 * @brief Describe the values, e.g. "CPU 35 %, Chip 1,983 of 2,032 KB free".
 * @param v The values.
 * @param pattern The text for a kind of memory: "%1" becomes the free and
 *                "%2" all of it, with the unit.
 * @param numbers How to write the numbers.
 * @param[out] out The text; what does not fit is cut off.
 * @param size Size of the buffer.
 */
void meter_describe(const MeterValues *v, const char *pattern, const MeterNumbers *numbers, char *out,
                    int size);

#endif
