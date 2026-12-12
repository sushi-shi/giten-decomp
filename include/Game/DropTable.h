#ifndef GITEN_GAME_DROPTABLE_H
#define GITEN_GAME_DROPTABLE_H

#include <EnumDomain.h>
#include <Game/ItemId.h>
#include <Ints.h>

typedef struct DropSlot {
    i16 item;
    i16 amount;
} DropSlot;

extern DropSlot g_dropSlots[16];

static __inline DropSlot* GetDropSlot(i16 slot) {
    return &g_dropSlots[slot];
}

static __inline void ClearDropSlot(i16 slot) {
    GetDropSlot(slot)->item = ITEM_ID_EMPTY;
    GetDropSlot(slot)->amount = 0;
}

extern i32 g_itemRemapHandle;

i16 GetItemRewardAt(i16 index);

void ClearDropSlots(void);

i16 AddDropSlot(i16 item, i16 amount);

i16 RemapItem(u16 item);

i16 RollItemAmount(i16 item, i16 count, i16 random);

static __inline i16 RollDropAmount(i16 item, i16 amount) {
    return RollItemAmount(item, amount, 1);
}

#endif
