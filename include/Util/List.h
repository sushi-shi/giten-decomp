#ifndef GITEN_UTIL_LIST_H
#define GITEN_UTIL_LIST_H

#include <rva.h>

typedef struct ListNode {
    struct ListNode* next;
    struct ListNode* prev;
} ListNode;

void* ListNext(void* node);

void* ListLast(void* node);
void ListInsertAfter(void* pos, void* node);

void* ListAppend(void* list, void* node);

void* ListUnlink(void* node);

void* ListPopLast(void* node);

#endif
