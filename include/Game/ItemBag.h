#ifndef GITEN_GAME_ITEMBAG_H
#define GITEN_GAME_ITEMBAG_H

#include <rva.h>

#include <Game/Character.h>
#include <Ints.h>

i16 GetBagItem(i16 index);

i16 ReadBagEntry(i16 index, ItemSlot* slot, i16* detail);

i16 CountBagItem(i16 item);

static __inline void LimitItemSlotToBag(ItemSlot* slot) {
    if (slot->quantity > CountBagItem(slot->item)) {
        slot->quantity = CountBagItem(slot->item);
    }
}

i16 TakeBagItems(i16 item, i16 count);

i16 StoreBagItem(i16 item, i16 count, i16 attachment);

i16 TakeBagItemsAt(i16 index, i16 item, i16 amount);

void CompactBag(void);

void ApplyItemEffect(i16 item, CharacterCore* user, CharacterCore* target);

#endif
