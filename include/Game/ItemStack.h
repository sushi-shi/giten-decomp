#ifndef GITEN_GAME_ITEMSTACK_H
#define GITEN_GAME_ITEMSTACK_H

#include <EnumDomain.h>
#include <Game/ItemId.h>
#include <Ints.h>

typedef union ItemStack {
    u32 value;
    struct {
        i16 item : 11;
        i16 attachment : 5;
        u16 count : 8;
        u16 detail : 7;
        u16 hasAttachment : 1;
    };
} ItemStack;

#define ClearItemStack(entry)                                                                      \
    do {                                                                                           \
        (entry)->item = ITEM_ID_EMPTY;                                                             \
        (entry)->attachment = 0;                                                                   \
        (entry)->count = 0;                                                                        \
        (entry)->detail = 0;                                                                       \
        (entry)->hasAttachment = 0;                                                                \
    } while (0)

#define HasItemStackAttachment(entry) ((entry)->hasAttachment)

static __inline i16 GetItemStackItem(const ItemStack* entry) {
    return entry->item;
}

static __inline i16 GetItemStackCount(const ItemStack* entry) {
    return entry->count;
}

static __inline void SetItemStackCount(ItemStack* entry, u8 count) {
    entry->count = count;
}

typedef struct ItemStackList {
    i16 count;
    ItemStack entries[64];
} ItemStackList;

static __inline i16 GetItemListCount(const ItemStackList* list) {
    return list->count;
}

#define GetItemListEntry(list, index) (&(list)->entries[(index)])

#define GetItemListItem(list, index) GetItemStackItem(GetItemListEntry((list), (index)))

#endif
