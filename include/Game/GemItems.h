#ifndef GITEN_GAME_GEMITEMS_H
#define GITEN_GAME_GEMITEMS_H

#include <Game/GemItemIndex.h>
#include <Game/ItemStack.h>
#include <Ints.h>

#include <stdio.h>

#define GEM_ITEM_COUNT 16

extern ItemStack g_gemItems[GEM_ITEM_COUNT];

#define GetGemItemEntry(index) (&g_gemItems[(index)])

u16 GetItemStackLimit(i16 id);

i16 GemItemIndex(i16 id);

i16 AddGemItemsAt(i16 index, u16 amount);

i16 TakeGemItemsAt(i16 index, i16 amount);

i16 GetGemItemBase(void);

void ResetGemItems(i16 base);

i16 AddGemItems(i16 id, u16 amount);
i16 TakeGemItems(i16 id, i16 amount);

i16 CountGemItemsAt(i16 index);
i16 CountGemItems(i16 id);

ItemStack* SaveGemItems(ItemStack* buffer);
ItemStack* RestoreGemItems(ItemStack* buffer);

i16 WriteGemItems(FILE* fp);
i16 ReadGemItems(FILE* fp);

b16 RunGemItemGift(void);

#endif
