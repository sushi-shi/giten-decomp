#ifndef GITEN_GAME_BAGITEMS_H
#define GITEN_GAME_BAGITEMS_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/Character.h>
#include <Game/ItemStack.h>
#include <Ints.h>

#include <stdio.h>

#define BAG_ENTRY_COUNT 64
#define BAG_ORDINARY_ENTRY_COUNT 48
#define BAG_SCENARIO_ENTRY_COUNT (BAG_ENTRY_COUNT - BAG_ORDINARY_ENTRY_COUNT)
#define ITEM_STACK_STANDARD_LIMIT 99

typedef enum ItemStashAction {
    ITEM_STASH_SAVE = 0,
    ITEM_STASH_RESTORE = 1
} ItemStashAction;

extern ItemStack g_bagItems[BAG_ENTRY_COUNT];

void ClearBag(void);

ItemStackList* CopyBagEntries(i16 first, i16 count, ItemStackList* list);

i16 RestoreBagEntries(ItemStackList* list);

void SetBagEntry(i16 index, i16 item, i16 attachment);

i16 TakeFromBagEntry(i16 index, i16 amount);

i16 TakeBagItemsFromEnd(i16 item, i16 amount);

ItemStack* GetBagEntry(i16 index);
i16 GetBagEntryCount(i16 index);

i16 CountBagEntries(void);

ItemStack* SaveOrRestoreBag(ItemStack* buffer, i16 action);

i16 TakeBagItemsAt(i16 index, i16 item, i16 amount);

i16 GetBagEntryDetail(i16 index);

#define ITEM_POOL_SIZE 64

extern ItemStack g_itemPool[ITEM_POOL_SIZE];

#define GetItemPoolEntry(index) (&g_itemPool[(index)])

i16 SetBagQuiet(i16 quiet);

b16 IsEquipCurseActive(const CharacterCore* character, i16 part);

i16 GetItemCategory(i16 id);

i16 CountHeldItem(i16 id);

ItemStack* GetPoolEntries(void);
i16 CountPoolEntries(void);
void ClearPool(void);

void AddToPool(i16 item, i16 amount);

void TakeFromPool(i16 item, u8 amount);

i16 AddBagItems(i16 item, i16 count, i16 attachment, i16 detail);

i16 AddScenarioBagItems(i16 item, i16 count);

typedef enum BagSearchGroup {
    BAG_SEARCH_ORDINARY = 1,
    BAG_SEARCH_SCENARIO = 2,
    BAG_SEARCH_ALL = BAG_SEARCH_ORDINARY | BAG_SEARCH_SCENARIO
} BagSearchGroup;

i16 FindBagItem(i16 item, u8 groups);

i16 AddToBagEntry(i16 index, u16 amount, u16 limit);

i16 SetBagEntryDetail(i16 index, i16 detail);

i16 FillBagEntry(i16 index, i16 item, u16 amount, u16 limit, i16 attachment, i16 detail);

void CompactBag(void);

i16 GetBagEntryAttachment(i16 index);
i16 DetachBagEntryItem(i16 index);
i16 AttachBagEntryItem(i16 index, i16 id);

i16 WriteBag(FILE* fp);
i16 ReadBag(FILE* fp);

#ifdef GITEN_BUGFIX
b32 RunBagDiscardMenu(void);
#else
void RunBagDiscardMenu(void);
#endif

void WaitMenuFrame(void);

#endif
