/**
 * @file tray.h
 * @brief The symbols of other programs beside the clock (portable).
 *
 * Only the data: which symbols there are, in which order, and what has
 * happened to them. The memory of the symbols belongs to the caller. The
 * messages of the programs are handled in server.c.
 */
#ifndef TRAY_H
#define TRAY_H

#include "applets.h"
#include "image.h"
#include "layout.h"
#include "motifs.h"

#define SYMBOL_MAX    (2 * MOTIF_SIZE)  /**< largest picture, see BAR_SIZE_MAX */
#define SYMBOL_ITEMS  8     /**< most items of a menu, see BAR_MENU_MAX */
#define SYMBOL_EVENTS 8     /**< most events that are kept */

/** @name Results of tray_add() besides the place */
/** @{ */
#define TRAY_FULL   (-1)    /**< there is no room */
#define TRAY_EXISTS (-2)    /**< there is one with this name */
/** @} */

/** An item of the context menu of a symbol. */
typedef struct SymbolItem {
    unsigned long id;       /**< number the program knows it by */
    int disabled;           /**< whether it cannot be chosen */
    int line;               /**< whether there is a line above it */
    char label[40];         /**< its text */
} SymbolItem;

/** Something the program has to be told. */
typedef struct SymbolEvent {
    int type;               /**< enum BarEventType */
    unsigned long value;    /**< depends on the type */
    Box box;                /**< where the symbol is on the screen */
} SymbolEvent;

/** A symbol. */
typedef struct Symbol {
    unsigned long number;               /**< identifies it, never used again */
    const void *client;                 /**< task of the program, NULL: a script */
    void *waiting;                      /**< its message for the next event, or NULL */
    char name[32];                      /**< its name */
    char hint[80];                      /**< its hint, "" for none */
    char file[256];                     /**< file of the picture, "" for none */
    char command[256];                  /**< command for a click, only of a script; "" for none */
    int load;                           /**< whether the file has to be read */
    int has_pixels;                     /**< whether there is a picture */
    int size;                           /**< its width and height */
    Argb pixels[SYMBOL_MAX * SYMBOL_MAX];   /**< size lines of as many pixels */
    int click_menu;                     /**< whether a click opens the menu, too */
    int item_count;                     /**< number of items in the menu */
    SymbolItem item[SYMBOL_ITEMS];      /**< its menu */
    int event_count;                    /**< number of events that are kept */
    SymbolEvent event[SYMBOL_EVENTS];   /**< these events, the oldest first */
} Symbol;

/** All symbols. */
typedef struct Tray {
    int count;                          /**< their number */
    Symbol *symbol[TRAY_MAX];           /**< the symbols, sorted */
    AppletList order;                   /**< those that come first, see tray_order() */
} Tray;

/**
 * @brief Add a symbol.
 * @param t The symbols.
 * @param s The new one; it stays in use until tray_remove().
 * @return Its place, #TRAY_FULL or #TRAY_EXISTS.
 */
int tray_add(Tray *t, Symbol *s);

/**
 * @brief Set the order of the symbols.
 * @param t The symbols; they are sorted anew.
 * @param order The names that come first, copied. All others follow, sorted by
 *              their names.
 */
void tray_order(Tray *t, const AppletList *order);

/**
 * @brief Find a symbol.
 * @param t The symbols.
 * @param number Its number.
 * @return Its place or -1.
 */
int tray_find(const Tray *t, unsigned long number);

/**
 * @brief Find a symbol by its name.
 * @param t The symbols.
 * @param name Its name.
 * @return Its place or -1.
 */
int tray_named(const Tray *t, const char *name);

/**
 * @brief Find the symbol of an applet.
 * @param t The symbols.
 * @param name Name of the applet; its case does not matter.
 * @return Its place or -1.
 */
int tray_applet(const Tray *t, const char *name);

/**
 * @brief Remove a symbol.
 * @param t The symbols.
 * @param i Its place.
 * @return The symbol, which belongs to the caller again.
 */
Symbol *tray_remove(Tray *t, int i);

/**
 * @brief Keep an event until the program asks for it.
 * @param s The symbol.
 * @param e The event, copied.
 * @return 0 if there are too many already; the event is lost then.
 */
int symbol_push(Symbol *s, const SymbolEvent *e);

/**
 * @brief Take the oldest event.
 * @param s The symbol.
 * @param[out] e The event.
 * @return 0 if there is none.
 */
int symbol_pop(Symbol *s, SymbolEvent *e);

#endif
