#ifndef GITEN_UTIL_LIST_H
#define GITEN_UTIL_LIST_H

#include <rva.h>

// Nodes start with next/prev pointers. ListAppend takes the address of the
// head pointer; the first node's prev points to that pointer storage.
typedef struct ListNode {
    struct ListNode* next;
    struct ListNode* prev;
} ListNode;

// The node after `node`, or NULL (also for a NULL `node`).
void* ListNext(void* node);

// The last node of the list that `node` starts.
void* ListLast(void* node);
void ListInsertAfter(void* pos, void* node);

// Links the chain at node after the tail of *list; returns the previous tail,
// or the head-pointer storage when empty. list and node must be nonnull.
void* ListAppend(void* list, void* node);

// Detaches node, clears both links and returns it without freeing storage.
// A first node's prev points to the head-pointer storage. node must be nonnull.
void* ListUnlink(void* node);

// Unlinks and returns the last node of the list that `node` starts.
void* ListPopLast(void* node);

#endif // GITEN_UTIL_LIST_H
