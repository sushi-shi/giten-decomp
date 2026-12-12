#include <rva.h>

#include <Mem/Alloc.h>
#include <Mem/Handle.h>

#include <string.h>

static HandleEntry s_handles[HANDLE_COUNT];

static __inline HandleEntry* GetHandleEntry(i32 handle) {
    return &s_handles[handle];
}

void ClearHandleTable(void) {
    i16 handle;
    for (handle = 0; handle < HANDLE_COUNT; handle++) {
        SetHandleEntry(handle, NULL, 0, HANDLE_FREE);
    }
}

i32 SetHandleEntry(i32 handle, void* ptr, u16 size, u16 flags) {
    GetHandleEntry(handle)->ptr = ptr;
    GetHandleEntry(handle)->size = size;
    GetHandleEntry(handle)->flags = flags;
    return handle;
}

u32 HandleSize(i32 handle) {
    return GetHandleSize(handle);
}

u32 GetHandleSize(i32 handle) {
    return GetHandleEntry(handle)->size & HANDLE_SIZE_MASK;
}

i32 AllocHandle(u32 size) {
    void* block = AllocCleared(1, size);
    return NewHandle(block, size);
}

i32 NewHandle(void* ptr, u32 size) {
    i16 handle;
    for (handle = HANDLE_FIRST; handle < HANDLE_COUNT; handle++) {
        if (!IsHandleUsed(handle)) {
            return SetHandleEntry(handle, ptr, size, HANDLE_IN_USE);
        }
    }
    return HANDLE_NONE;
}

i16 IsHandleUsed(i32 handle) {
    return GetHandleEntry(handle)->flags & HANDLE_IN_USE;
}

i32 AllocArrayHandle(u16 count, u16 size) {
    void* block = AllocCleared(count, size);
    return NewArrayHandle(block, count, size);
}

i32 NewArrayHandle(void* ptr, u16 count, u16 size) {
    return NewHandle(ptr, count * size);
}

i32 CreateArrayHandle(u16 count, u16 size) {
    return AllocArrayHandle(count, size);
}

i32 NewBlockHandle(u16 size) {
    return AllocHandle(size);
}

i32 NewStringHandle(const char* text) {
    u32 size = strlen(text) + 1;
    char* copy = AllocCleared(1, size);
    strcpy(copy, text);
    return NewHandle(copy, size);
}

i32 ResizeHandle(i32 handle, u32 size) {
    void* block;
    if (handle == HANDLE_NONE) {
        return AllocHandle(size);
    }
    block = ReallocBlock(HandlePtr(handle), size);
    return SetHandlePtr(handle, block, size);
}

void* HandlePtr(i32 handle) {
    return GetHandleEntry(handle)->ptr;
}

i32 SetHandlePtr(i32 handle, void* ptr, u16 size) {
    return SetHandleEntry(handle, ptr, size, HANDLE_IN_USE);
}

i32 FreeHandle(i32 handle) {
    if (handle == HANDLE_NONE) {
        return HANDLE_NONE;
    }
    FreeBlock(HandlePtr(handle));
    return ClearHandle(handle);
}

i32 ClearHandle(i32 handle) {
    SetHandleEntry(handle, NULL, 0, HANDLE_FREE);
    return HANDLE_NONE;
}

void* HandleWritePtr(i32 handle) {
    return HandlePtr(handle);
}

void* HandleReadPtr(i32 handle) {
    return HandlePtr(handle);
}

void* HandleAccessPtr(i32 handle) {
    return HandlePtr(handle);
}

i32 GetListTail(i32 list) {
    return HandleListTail(list);
}

i32 AppendList(i32 list, i32 node) {
    return HandleListAppend(list, node);
}

i32 PopListTail(i32 list, i32* node) {
    return HandleListPopTail(list, node);
}

i32 HandleListTail(i32 node) {
    ListLink* link;
    if (node == HANDLE_NONE) {
        return HANDLE_NONE;
    }
    link = HandleListNodeForRead(node);
    while (link->next != HANDLE_NONE) {
        node = link->next;
        link = HandleListNodeForRead(node);
    }
    return node;
}

i32 HandleListAppend(i32 list, i32 node) {
    i32 tail = HandleListTail(list);
    if (tail == HANDLE_NONE) {
        return node;
    }
    return HandleListInsertAfter(tail, node);
}

i32 HandleListPopTail(i32 list, i32* node) {
    i32 tail = HandleListTail(list);
    *node = tail;
    return HandleListUnlink(tail);
}

ListLink* HandleListNodeForRead(i32 node) {
    return HandleReadPtr(node);
}

ListLink* HandleListNodeForWrite(i32 node) {
    return HandleWritePtr(node);
}

i32 HandleListHead(i32 node) {
    ListLink* link;
    if (node == HANDLE_NONE) {
        return HANDLE_NONE;
    }
    link = HandleListNodeForRead(node);
    while (link->prev != HANDLE_NONE) {
        node = link->prev;
        link = HandleListNodeForRead(node);
    }
    return node;
}

i32 HandleListUnlink(i32 node) {
    ListLink* link;
    i32 prev;
    i32 next;
    if (node == HANDLE_NONE) {
        return HANDLE_NONE;
    }
    link = HandleListNodeForWrite(node);
    prev = link->prev;
    next = link->next;
    link->next = HANDLE_NONE;
    link->prev = HANDLE_NONE;
    if (prev != HANDLE_NONE) {
        HandleListNodeForWrite(prev)->next = next;
    }
    if (next != HANDLE_NONE) {
        HandleListNodeForWrite(next)->prev = prev;
    }
    if (prev == HANDLE_NONE) {
        return HandleListHead(next);
    }
    return HandleListHead(prev);
}

i32 HandleListInsertAfter(i32 pos, i32 node) {
    ListLink* link;
    i32 tail;
    i32 next;
    i32 prev;
    if (pos == HANDLE_NONE) {
        return node;
    }
    tail = HandleListTail(node);
    next = HandleListNodeForWrite(pos)->next;
    if (next == HANDLE_NONE) {
        HandleListNodeForWrite(node)->prev = pos;
    } else {
        link = HandleListNodeForWrite(next);
        prev = link->prev;
        link->prev = tail;
        HandleListNodeForWrite(node)->prev = prev;
    }
    next = HandleListNodeForRead(pos)->next;
    HandleListNodeForWrite(tail)->next = next;
    HandleListNodeForWrite(pos)->next = node;
    return HandleListHead(pos);
}

i32 HandleListNext(i32 node) {
    if (node == HANDLE_NONE) {
        return HANDLE_NONE;
    }
    return HandleListNodeForRead(node)->next;
}

i32 HandleListPrev(i32 node) {
    if (node == HANDLE_NONE) {
        return HANDLE_NONE;
    }
    return HandleListNodeForRead(node)->prev;
}
