/**
 * @file packlist.h
 * @brief Sorts applications and packs them into one block (portable).
 */
#ifndef PACKLIST_H
#define PACKLIST_H

#include "applist.h"

/** An application while the drawer is read. */
typedef struct AppNode {
    struct AppNode *next;   /**< the next one or NULL */
    AppEntry app;           /**< the application, its strings are elsewhere */
} AppNode;

/**
 * @brief Insert an application, sorted by name, and set its main category.
 * @param first The first node of the list, changed if necessary.
 * @param node The new node.
 */
void packlist_insert(AppNode **first, AppNode *node);

/**
 * @brief Size of the block for a list.
 * @param first The first node or NULL.
 * @return The size in bytes.
 */
unsigned long packlist_size(const AppNode *first);

/**
 * @brief Copy a list with all strings into one block.
 *
 * AppEntry.quick is the position in the file before and the place, counted
 * from 1 on without gaps, in the new list. Equal positions are sorted by name.
 *
 * @param first The first node or NULL.
 * @param block Memory of packlist_size() bytes, aligned for pointers.
 * @return The list, at the start of the block.
 */
const AppList *packlist_write(const AppNode *first, void *block);

/**
 * @brief The order of the quick launch area after a change.
 * @param list The list.
 * @param app The application that is moved, added or removed.
 * @param place Its new place from 1 on, 0 to remove it; too large: the last.
 * @param[out] order The applications in the new order, places in the list.
 * @param max Size of the array.
 * @return Their number, -1 if there are too many.
 */
int packlist_order(const AppList *list, unsigned long app, unsigned long place, short *order,
                   int max);

#endif
