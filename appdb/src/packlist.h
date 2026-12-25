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
 * @brief Insert an application, sorted by name.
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
 * @param first The first node or NULL.
 * @param block Memory of packlist_size() bytes, aligned for pointers.
 * @return The list, at the start of the block.
 */
const AppList *packlist_write(const AppNode *first, void *block);

#endif
