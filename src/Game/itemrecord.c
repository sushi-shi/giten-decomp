#include <rva.h>

#include <File/DataFile.h>
#include <File/DataFileKind.h>
#include <File/DataTableId.h>
#include <Game/Alignment.h>
#include <Game/AlignmentSide.h>
#include <Game/BagItems.h>
#include <Game/BattleEffect.h>
#include <Game/Clock.h>
#include <Game/Condition.h>
#include <Game/DemonTable.h>
#include <Game/DropTable.h>
#include <Game/DropTableEncoding.h>
#include <Game/EquipSlotIndex.h>
#include <Game/Field.h>
#include <Game/FieldSight.h>
#include <Game/GameState.h>
#include <Game/GemItems.h>
#include <Game/ItemBag.h>
#include <Game/ItemBonus.h>
#include <Game/ItemCurse.h>
#include <Game/ItemEffect.h>
#include <Game/ItemId.h>
#include <Game/ItemPool.h>
#include <Game/ItemRecord.h>
#include <Game/Pool.h>
#include <Game/SpecialItems.h>
#include <Game/StateStack.h>
#include <Game/StatUpdate.h>
#include <Input/Mouse.h>
#include <Input/MouseClickState.h>
#include <Mem/Alloc.h>
#include <Mem/Handle.h>
#include <Platform/PlatformApi.h>
#include <Script/EventFlags.h>
#include <Script/ScenarioFlag.h>
#include <Script/Script.h>
#include <Script/ScriptVars.h>
#include <Text/TextAttr.h>
#include <Text/TextPlane.h>
#include <Text/TextWindow.h>
#include <Ui/Menu.h>
#include <Ui/MenuBox.h>
#include <Ui/MenuStep.h>
#include <Util/BitChangeMode.h>
#include <Util/Range.h>
#include <Util/Scratch.h>

#include <limits.h>
#include <stdio.h>
#include <string.h>

ItemStack g_gemItems[GEM_ITEM_COUNT] = {0};

ItemStack g_itemPool[ITEM_POOL_SIZE] = {0};

ItemStack g_bagItems[BAG_ENTRY_COUNT] = {0};

static ItemRecord s_usedItem = {0};

static i32 s_itemDataHandle = 0;

static i32 s_itemIndexHandle = 0;

i32 g_itemRemapHandle = 0;

char* g_itemNameText = NULL;

char* g_itemDescriptionText = NULL;

static i16 s_bagQuiet = 0;

static i16 s_gemItemBase = 0;

static i16 s_giftItemBase = 0;

static MenuBox* s_giftMenu = NULL;

static TimedItemFlag s_timedItemFlags[8] = {
    {EVENT_FLAG_BANK_SCENARIO, SCENARIO_WITHERED_LOVER_RIGHT_LEG},
    {EVENT_FLAG_BANK_SCENARIO, SCENARIO_WITHERED_LOVER_LEFT_LEG},
    {EVENT_FLAG_BANK_SCENARIO, SCENARIO_WITHERED_LOVER_RIGHT_ARM},
    {EVENT_FLAG_BANK_SCENARIO, SCENARIO_WITHERED_LOVER_LEFT_ARM},
    {EVENT_FLAG_BANK_SCENARIO, SCENARIO_WITHERED_LOVER_CHEST},
    {EVENT_FLAG_BANK_SCENARIO, SCENARIO_WITHERED_LOVER_ABDOMEN},
    {EVENT_FLAG_BANK_SCENARIO_2, SCENARIO_2_WITHERED_LOVER_HEAD},
    {-1, -1},
};

static const i16 s_giftFamiliarity[16] = {2, 2, 3, 3, 4, 5, 6, 7, 8, 9, 10, 20, 30, 40, 50, 60};

DropSlot g_dropSlots[DROP_SLOT_COUNT];

ItemRecord g_loadedItem;

ItemTable* GetItemTableData(void) {
    return HandleReadPtr(s_itemDataHandle);
}

const u8* GetItemRecordData(i16 id) {
    ItemTable* table = GetItemTableData();
    if (id >= table->count || id < 0) {
        id = ITEM_WOUND_MEDICINE;
    }
    return OffsetBy(table, table->offsets[id]);
}

#define ReadItemTargeting(record, src)                                                             \
    ((record)->params[4] = *(src)++, (record)->params[5] = *(src)++, (record)->params[6] = *(src)++)

static __inline const u8* ReadItemRestoreParameters(ItemRecord* record, const u8* src) {
    record->params[7] = *src++;
    record->params[8] = *src++;
    record->params[9] = *src++;
    return src;
}

static __inline const u8* ReadItemAttackParameters(ItemRecord* record, const u8* src) {
    record->params[0xc] = *src++;
    record->params[0xd] = *src++;
    record->params[0xe] = *src++;
    record->params[0xf] = *src++;
    return src;
}

ItemRecord* DecodeItemRecord(ItemRecord* record, i16 id) {
    const u8* src = GetItemRecordData(id);

    memset(record, 0, sizeof(ItemRecord));
    record->params[0x15] = 0xff;
    record->id = id;
    memcpy(&record->price, src, sizeof(record->price));
    src += sizeof(record->price);
    record->kind = *src++;
    switch (record->kind) {
        case ITEM_KIND_RESTORATIVE:
            src = ReadItemValueRange(record, src);
            ReadItemTargeting(record, src);
            src = ReadItemRestoreParameters(record, src);
            record->params[0x10] = *src;
            record->params[0xa] = *src++;
            record->params[0x32] = *src++;
            src = ReadItemMessages(record, src, 1, 1);
            break;
        case ITEM_KIND_INCENSE:
            src = ReadItemValueRange(record, src);
            ReadItemTargeting(record, src);
            record->params[0xb] = *src++;
            break;
        case ITEM_KIND_ENHANCER:
            src = ReadItemValueRange(record, src);
            ReadItemTargeting(record, src);
            src = ReadItemMessages(record, src, 1, 1);
            break;
        case ITEM_KIND_ATTACK:
            src = ReadItemValueRange(record, src);
            ReadItemTargeting(record, src);
            src = ReadItemAttackParameters(record, src);
            record->params[0xa] = *src;
            record->params[0x10] = *src++;
            record->params[0x11] = *src++;
            record->params[0x32] = *src++;
            src = ReadItemMessages(record, src, 1, 1);
            break;
        case 5:
            src = ReadItemValueRange(record, src);
            ReadItemTargeting(record, src);
            record->params[0x11] = *src++;
            src = ReadItemMessages(record, src, 1, 1);
            break;
        case 6:
            src = ReadItemValueRange(record, src);
            record->params[4] = *src++;
            record->params[5] = *src++;
            record->params[0x12] = *src++;
            record->params[0x13] = *src++;
            break;
        case ITEM_KIND_SOFTWARE:
            src = ReadItemValueRange(record, src);
            ReadItemTargeting(record, src);
            record->params[0x14] = *src++;
            break;
        case ITEM_KIND_KEYCARD:
            src = ReadItemValueRange(record, src);
            ReadItemTargeting(record, src);
            break;
        case ITEM_KIND_GEM:
            src = ReadItemValueRange(record, src);
            ReadItemTargeting(record, src);
            record->params[0xb] = *src++;
            src = ReadItemAttackParameters(record, src);
            record->params[0xa] = *src;
            record->params[0x10] = *src++;
            record->params[0x31] = *src++;
            record->params[0x31] = *src++;
            src = ReadItemRestoreParameters(record, src);
            record->params[0xa] = *src++;
            record->params[0x32] = *src++;
            src = ReadItemMessages(record, src, 1, 1);
            break;
        case ITEM_KIND_SCENARIO:
            src = ReadItemValueRange(record, src);
            ReadItemTargeting(record, src);
            break;
        case ITEM_KIND_WEAPON:
            src = ReadItemEquipEffect(record, src);
            record->params[0x19] = *src++;
            record->params[0x1a] = *src++;
            record->params[0x1b] = *src++;
            record->params[0x1c] = *src++;
            record->params[0x21] = *src++;
            record->params[6] = *src++;
            record->params[0x1d] = *src++;
            record->params[0x1e] = *src++;
            record->params[0x1f] = *src++;
            record->params[0x20] = *src++;
            src = ReadItemExtraPair(record, src);
            record->params[0x24] = *src++;
            record->params[0x25] = *src++;
            record->params[0x26] = *src++;
            src = ReadItemValueRangeAlt(record, src);
            record->params[0x2d] = *src++;
            record->params[0x2e] = *src++;
            src = ReadItemMessages(record, src, 1, 0);
            break;
        case ITEM_KIND_GUN:
            src = ReadItemEquipEffect(record, src);
            record->params[0x19] = *src++;
            record->params[0x1b] = *src++;
            record->params[0x1c] = *src++;
            record->params[0x1f] = *src++;
            record->params[0x20] = *src++;
            src = ReadItemExtraPair(record, src);
            record->params[0x27] = *src++;
            record->params[0x28] = *src++;
            record->params[0x29] = *src++;
            record->params[0x2a] = *src++;
            record->params[0x2b] = *src++;
            record->params[6] = *src++;
            record->params[0x32] = *src++;
            break;
        case ITEM_KIND_AMMO:
            src = ReadItemEquipEffect(record, src);
            record->params[0x19] = *src++;
            record->params[0x21] = *src++;
            record->params[0x24] = *src++;
            record->params[0x27] = *src++;
            record->params[0x32] = *src++;
            break;
        case ITEM_KIND_FULL_BODY_ARMOR:
        case ITEM_KIND_HEAD_ARMOR:
        case ITEM_KIND_BODY_ARMOR:
        case ITEM_KIND_ARM_ARMOR:
        case ITEM_KIND_LEG_ARMOR:
            src = ReadItemEquipEffect(record, src);
            record->params[0x1a] = *src++;
            record->params[0x2c] = *src++;
            record->params[0x2f] = *src++;
            record->params[0x30] = *src++;
            record->params[0x21] = *src++;
            record->params[0x1f] = *src++;
            src = ReadItemExtraPair(record, src);
            record->params[0x25] = *src++;
            break;
        case ITEM_KIND_ACCESSORY:
            src = ReadItemEquipEffect(record, src);
            record->params[0x25] = *src++;
            src = ReadItemValueRangeAlt(record, src);
            src = ReadItemMessages(record, src, 1, 0);
            record->params[0xb] = 11;
            break;
    }
    strcpy(g_itemNameText, (const char*)src);
    record->name = g_itemNameText;
    while (*src != 0) {
        src++;
    }
    strcpy(g_itemDescriptionText, (const char*)(src + 1));
    record->description = g_itemDescriptionText;
    return record;
}

const u8* ReadItemValueRange(ItemRecord* item, const u8* src) {
    item->params[0] = *src++;
    item->params[1] = *src++;
    item->params[2] = *src++;
    item->params[3] = *src++;
    return src;
}

const u8* ReadItemMessages(ItemRecord* item, const u8* src, i16 first, i16 second) {
    if (first) {
        item->beforeMessage.script = *src++;
        item->beforeMessage.entry = *src++;
    }
    if (second) {
        item->afterMessage.script = *src++;
        item->afterMessage.entry = *src++;
    }
    return src;
}

const u8* ReadItemEquipEffect(ItemRecord* item, const u8* src) {
    item->params[0x15] = *src++;
    item->params[0x16] = *src++;
    item->params[0x17] = *src++;
    item->params[0x18] = *src++;
    return src;
}

const u8* ReadItemExtraPair(ItemRecord* item, const u8* src) {
    item->params[0x22] = *src++;
    item->params[0x23] = *src++;
    return src;
}

const u8* ReadItemValueRangeAlt(ItemRecord* item, const u8* src) {
    item->params[0] = *src++;
    item->params[1] = *src++;
    item->params[0x13] = *src++;
    item->params[3] = *src++;
    return src;
}

void LoadItemFiles(void) {
    FILE* fp;
    i16 count;
    i16 id;

    fp = OpenDataFile(DATA_TABLE_ITEM_RECORDS, DATA_FILE_ITEM_RECORDS, 0);
    s_itemDataHandle = ReadCryptHandle(fp);
    CloseDataFile(fp);

    fp = OpenDataFile(DATA_TABLE_ITEM_INDEX, DATA_FILE_TABLE, 0);
    s_itemIndexHandle = ReadRawHandle(fp);
    g_itemRemapHandle = ReadRawHandle(fp);
    CloseDataFile(fp);

    g_itemNameText = AllocCleared(0x100, 1);
    g_itemDescriptionText = AllocCleared(0x100, 1);

    count = GetItemTableData()->count;
    for (id = 0; id < count; id++) {
        if (GetItemKind(id) == ITEM_KIND_GEM) {
            break;
        }
    }
    ResetGemItems(id);
}

i16 GetItemRewardAt(i16 index) {
    i16* rewards = HandleReadPtr(s_itemIndexHandle);
    return rewards[index];
}

char* GetLoadedRecordName(i16 id) {
    DecodeItemRecord(&g_loadedItem, id);
    return g_loadedItem.name;
}

i16 GetItemKind(i16 id) {
    DecodeItemRecord(&g_loadedItem, id);
    return g_loadedItem.kind;
}

char* GetItemDescription(i16 id) {
    DecodeItemRecord(&g_loadedItem, id);
    return g_loadedItem.description;
}

i32 GetItemPrice(i16 id) {
    DecodeItemRecord(&g_loadedItem, id);
    return GetItemRecordPrice(&g_loadedItem);
}

i16 GetItemValueHigh(i16 id) {
    DecodeItemRecord(&g_loadedItem, id);
    return g_loadedItem.params[1];
}

i16 GetItemValueLow(i16 id) {
    DecodeItemRecord(&g_loadedItem, id);
    return g_loadedItem.params[0];
}

ItemRecord* GetLoadedRecord(i16 id) {
    return DecodeItemRecord(&g_loadedItem, id);
}

u16 GetItemStackLimit(i16 id) {
    DecodeItemRecord(&g_loadedItem, id);
    switch (g_loadedItem.kind) {
        case ITEM_KIND_RESTORATIVE:
        case ITEM_KIND_INCENSE:
        case ITEM_KIND_ENHANCER:
        case ITEM_KIND_ATTACK:
        case 5:
        case 6:
        case ITEM_KIND_SOFTWARE:
        case ITEM_KIND_KEYCARD:
            return ITEM_STACK_STANDARD_LIMIT;
        case ITEM_KIND_GEM:
            return ITEM_STACK_STANDARD_LIMIT;
        case ITEM_KIND_SCENARIO:
            return ITEM_STACK_STANDARD_LIMIT;
        case ITEM_KIND_WEAPON:
        case ITEM_KIND_GUN:
            return 1;
        case ITEM_KIND_AMMO:
            return ITEM_STACK_STANDARD_LIMIT;
        case ITEM_KIND_FULL_BODY_ARMOR:
        case ITEM_KIND_HEAD_ARMOR:
        case ITEM_KIND_BODY_ARMOR:
        case ITEM_KIND_ARM_ARMOR:
        case ITEM_KIND_LEG_ARMOR:
            return 1;
        case ITEM_KIND_ACCESSORY:
            return ITEM_STACK_STANDARD_LIMIT;
    }
    return 1;
}

i16 RemapItem(u16 item) {
    u16* pairs = HandleReadPtr(g_itemRemapHandle);
    i16 i = 0;

    while (pairs[i] != 0xffff) {
        if (pairs[i] == item) {
            return pairs[i + 1];
        }
        i += 2;
    }
    return 0;
}

i16 RollItemAmount(i16 item, i16 count, i16 random) {
    i16 high = GetItemValueHigh(item);
    i16 low = GetItemValueLow(item);
    i16 total = 0;
    i16 i;

    for (i = 0; i < count; i++) {
        if (random) {
            total += RandomAverage(low, high, 0);
        } else {
            total += high;
        }
    }
    return total;
}

b16 IsEquipCurseActive(const CharacterCore* character, i16 part) {
    ItemSlot slot = GetEquipSlot(character, part);
    const ItemRecord* record;

    if (slot.item < 1) {
        return false;
    }
    record = GetLoadedRecord(slot.item);
    if (GetItemCurse(record) == ITEM_CURSE_NONE) {
        return false;
    }
    return GetItemCurseLevel(record) > character->level;
}

i16 GetItemCategory(i16 id) {
    DecodeItemRecord(&g_loadedItem, id);
    switch (g_loadedItem.kind) {
        case ITEM_KIND_RESTORATIVE:
        case ITEM_KIND_INCENSE:
        case ITEM_KIND_ENHANCER:
        case ITEM_KIND_ATTACK:
        case 5:
        case 6:
        case ITEM_KIND_SOFTWARE:
        case ITEM_KIND_KEYCARD:
        case ITEM_KIND_GEM:
        case ITEM_KIND_SCENARIO:
            return EQUIP_PART_NONE;
        case ITEM_KIND_WEAPON:
            return EQUIP_PART_WEAPON;
        case ITEM_KIND_GUN:
            return EQUIP_PART_GUN;
        case ITEM_KIND_AMMO:
            return EQUIP_PART_AMMO;
        case ITEM_KIND_FULL_BODY_ARMOR:
            return EQUIP_PART_BODY;
        case ITEM_KIND_HEAD_ARMOR:
            return EQUIP_PART_HEAD;
        case ITEM_KIND_BODY_ARMOR:
            return EQUIP_PART_BODY;
        case ITEM_KIND_ARM_ARMOR:
            return EQUIP_PART_ARMS;
        case ITEM_KIND_LEG_ARMOR:
            return EQUIP_PART_LEGS;
        case ITEM_KIND_ACCESSORY:
            return EQUIP_PART_ACCESSORY;
    }
    return EQUIP_PART_NONE;
}

i16 SetBagQuiet(i16 quiet) {
    i16 previous = s_bagQuiet;

    s_bagQuiet = quiet;
    return previous;
}

i16 CountHeldItem(i16 id) {
    if (GemItemIndex(id) != GEM_ITEM_INDEX_NONE) {
        return CountGemItems(id);
    }
    return CountBagItem(id);
}

i16 StoreBagItem(i16 item, i16 count, i16 attachment) {
    i16 stored;
    i16 left;

    if (item < 1) {
        return count;
    }
    if (GemItemIndex(item) != GEM_ITEM_INDEX_NONE) {
        stored = count;
        AddGemItems(item, count);
    } else {
        GetLoadedRecord(item);
        stored = 0;
        while (count != 0) {
            left = AddBagItems(item, count, attachment, 0);
            stored += count - left;
            count = left;
            if (s_bagQuiet == 0) {
                if (count > 0) {
#ifdef GITEN_BUGFIX
                    if (!RunBagDiscardMenu()) {
                        break;
                    }
#else
                    RunBagDiscardMenu();
#endif
                }
            } else {
                count = 0;
            }
        }
    }
    if (s_bagQuiet == 0) {
        StampSpecialItem(item);
    }
    return stored;
}

i16 TakeBagItems(i16 item, i16 count) {
    if (GemItemIndex(item) != GEM_ITEM_INDEX_NONE) {
        TakeGemItems(item, count);
        return count;
    }
    return count - TakeBagItemsFromEnd(item, count);
}

ItemStack* GetPoolEntries(void) {
    return g_itemPool;
}

i16 CountPoolEntries(void) {
    i16 count = 0;
    i16 i;

    for (i = 0; i < ITEM_POOL_SIZE; i++) {
        if (GetItemStackItem(GetItemPoolEntry(i)) != ITEM_ID_EMPTY) {
            count++;
        }
    }
    return count;
}

void ClearPool(void) {
    i16 i;

    for (i = 0; i < ITEM_POOL_SIZE; i++) {
        GetItemPoolEntry(i)->item = ITEM_ID_EMPTY;
        GetItemPoolEntry(i)->count = 0;
    }
}

void AddToPool(i16 item, i16 amount) {
    i16 room;
    i16 i;

    for (i = 0; i < ITEM_POOL_SIZE; i++) {
        if (GetItemStackItem(GetItemPoolEntry(i)) == item) {
            if (GetItemStackCount(GetItemPoolEntry(i)) + amount <= ITEM_STACK_STANDARD_LIMIT) {
                GetItemPoolEntry(i)->count += amount;
                return;
            }
            room = ITEM_STACK_STANDARD_LIMIT - GetItemStackCount(GetItemPoolEntry(i));
            GetItemPoolEntry(i)->count += room;
            amount -= room;
        }
    }
    for (i = 0; i < ITEM_POOL_SIZE; i++) {
        if (GetItemStackItem(GetItemPoolEntry(i)) == ITEM_ID_EMPTY) {
            GetItemPoolEntry(i)->item = item;
            GetItemPoolEntry(i)->count = amount;
            return;
        }
    }
}

void TakeFromPool(i16 item, u8 amount) {
    i16 i;

    for (i = 0; i < ITEM_POOL_SIZE; i++) {
        if (GetItemStackItem(GetItemPoolEntry(i)) == item) {
            GetItemPoolEntry(i)->count -= amount;
            if (GetItemStackCount(GetItemPoolEntry(i)) == 0) {
                GetItemPoolEntry(i)->count = 0;
                GetItemPoolEntry(i)->item = ITEM_ID_EMPTY;
            }
            return;
        }
    }
}

i16 GivePooledItems(void) {
    i16 left = 0;
    i16 item;
    i16 amount;
    i16 i;

    for (i = 0; i < ITEM_POOL_SIZE; i++) {
        if (GetItemStackItem(GetItemPoolEntry(i)) != ITEM_ID_EMPTY) {
            item = RemapItem(GetItemStackItem(GetItemPoolEntry(i)));
            amount = GetItemStackCount(GetItemPoolEntry(i));
            if (item != ITEM_ID_NONE) {
                amount = RollItemAmount(
                    GetItemStackItem(GetItemPoolEntry(i)),
                    GetItemStackCount(GetItemPoolEntry(i)),
                    0
                );
            } else {
                item = GetItemStackItem(GetItemPoolEntry(i));
            }
            amount -= StoreBagItem(item, amount, GEM_ITEM_INDEX_NONE);
            if (amount < 0) {
                amount = 0;
            }
            left += amount;
        }
    }
    return left;
}

void TakePooledItems(void) {
    i16 i;

    for (i = 0; i < ITEM_POOL_SIZE; i++) {
        if (GetItemStackItem(GetItemPoolEntry(i)) != ITEM_ID_EMPTY) {
            TakeBagItems(
                GetItemStackItem(GetItemPoolEntry(i)),
                GetItemStackCount(GetItemPoolEntry(i))
            );
        }
    }
}

void ClearBag(void) {
    i16 i;

    for (i = 0; i < BAG_ENTRY_COUNT; i++) {
        ClearItemStack(&g_bagItems[i]);
    }
}

ItemStackList* CopyBagEntries(i16 first, i16 count, ItemStackList* list) {
    i16 copied = 0;
    i16 i;

    if (list == NULL) {
        list = AllocCleared(1, count * sizeof(ItemStack) + sizeof(list->count));
    }
    count += first;
    if (count > BAG_ENTRY_COUNT) {
        count = BAG_ENTRY_COUNT;
    }
    for (i = first; i < count; i++) {
        if (GetItemStackItem(&g_bagItems[i]) != ITEM_ID_EMPTY) {
            *GetItemListEntry(list, copied++) = g_bagItems[i];
        }
    }
    list->count = copied;
    return list;
}

i16 RestoreBagEntries(ItemStackList* list) {
    i16 i;

    if (list == NULL) {
        return 0;
    }
    for (i = 0; i < GetItemListCount(list); i++) {
        g_bagItems[i] = *GetItemListEntry(list, i);
    }
    return GetItemListCount(list);
}

b32 PooledItemsFit(void) {
    i16 previousQuiet = SetBagQuiet(1);
    ItemStackList* savedBag = CopyBagEntries(0, BAG_ENTRY_COUNT, NULL);
    ItemStack* savedGems = SaveGemItems(NULL);
    i16 left = GivePooledItems();
    i16 i;

    ClearBag();
    ResetGemItems(GetGemItemBase());
    RestoreBagEntries(savedBag);
    for (i = 0; i < GEM_ITEM_COUNT; i++) {
        AddGemItems(GetItemStackItem(&savedGems[i]), GetItemStackCount(&savedGems[i]));
    }
    FreeBlock(savedBag);
    FreeBlock(savedGems);
    SetBagQuiet(previousQuiet);
    return left <= 0;
}

void ClearDropSlots(void) {
    i16 i;

    for (i = 0; i < DROP_SLOT_COUNT; i++) {
        ClearDropSlot(i);
    }
}

i16 AddDropSlot(i16 item, i16 amount) {
    i16 remap;
    i16 i;

    if (item < 1) {
        return -1;
    }
    remap = RemapItem(item);
    if (remap != 0) {
        amount = RollDropAmount(item, amount);
        item = remap;
    }
    for (i = 0; i < DROP_SLOT_COUNT; i++) {
        if (GetDropSlot(i)->item < 1 || GetDropSlot(i)->item == item) {
            GetDropSlot(i)->item = item;
            GetDropSlot(i)->amount += amount;
            return i;
        }
    }
    return -1;
}

i16 FindBagItem(i16 item, u8 groups) {
    i16 i;

    if (groups & BAG_SEARCH_ORDINARY) {
        for (i = BAG_ORDINARY_ENTRY_COUNT - 1; i >= 0; i--) {
            if (GetItemStackItem(&g_bagItems[i]) == item) {
                return i;
            }
        }
    }
    if (groups & BAG_SEARCH_SCENARIO) {
        for (i = BAG_ENTRY_COUNT - 1; i >= BAG_ORDINARY_ENTRY_COUNT; i--) {
            if (GetItemStackItem(&g_bagItems[i]) == item) {
                return i;
            }
        }
    }
    return -1;
}

i16 CountBagItem(i16 item) {
    i16 total = 0;
    i16 i;

    for (i = 0; i < BAG_ENTRY_COUNT; i++) {
        if (GetItemStackItem(&g_bagItems[i]) == item) {
            total += GetItemStackCount(&g_bagItems[i]);
        }
    }
    return total;
}

void SetBagEntry(i16 index, i16 item, i16 attachment) {
    g_bagItems[index].item = item;
    if (attachment != GEM_ITEM_INDEX_NONE) {
        g_bagItems[index].attachment = attachment;
        g_bagItems[index].hasAttachment = true;
    } else {
        g_bagItems[index].attachment = 0;
        g_bagItems[index].hasAttachment = false;
    }
    g_bagItems[index].count = 0;
    g_bagItems[index].detail = 0;
}

i16 AddToBagEntry(i16 index, u16 amount, u16 limit) {
    u16 total = GetItemStackCount(&g_bagItems[index]) + amount;

    if (total > limit) {
        amount = limit - GetItemStackCount(&g_bagItems[index]);
    }
    g_bagItems[index].count += amount;
    return amount;
}

i16 TakeFromBagEntry(i16 index, i16 amount) {
    if (amount > GetItemStackCount(&g_bagItems[index])) {
        amount = GetItemStackCount(&g_bagItems[index]);
    }
    amount &= 0xff;
    g_bagItems[index].count -= amount;
    if (GetItemStackCount(&g_bagItems[index]) == 0) {
        SetBagEntry(index, ITEM_ID_EMPTY, GEM_ITEM_INDEX_NONE);
    }
    return amount;
}

i16 SetBagEntryDetail(i16 index, i16 detail) {
    i16 previous = g_bagItems[index].detail;

    g_bagItems[index].detail = detail;
    return previous;
}

i16 FillBagEntry(i16 index, i16 item, u16 amount, u16 limit, i16 attachment, i16 detail) {
    if (GetItemStackItem(&g_bagItems[index]) == ITEM_ID_EMPTY) {
        SetBagEntry(index, item, attachment);
    } else if (GetItemStackItem(&g_bagItems[index]) != item) {
        return 0;
    }
    SetBagEntryDetail(index, detail);
    return AddToBagEntry(index, amount, limit);
}

void CompactBagCore(void) {
#ifdef GITEN_BUGFIX
    ItemStack scenarioItems[BAG_ENTRY_COUNT];
#else
    ItemStack scenarioItems[BAG_SCENARIO_ENTRY_COUNT];
#endif
    i16 kept = 0;
    i16 i;
    i16 j;

#ifdef GITEN_BUGFIX
    for (i = 0; i < BAG_ENTRY_COUNT; i++) {
#else
    for (i = 0; i < BAG_SCENARIO_ENTRY_COUNT; i++) {
#endif
        ClearItemStack(&scenarioItems[i]);
    }
    for (i = 0; i < BAG_ENTRY_COUNT; i++) {
        if (GetItemStackItem(&g_bagItems[i]) != ITEM_ID_EMPTY
            && GetItemKind(GetItemStackItem(&g_bagItems[i])) == ITEM_KIND_SCENARIO) {
#ifdef GITEN_BUGFIX
            scenarioItems[kept++] = g_bagItems[i];
#else
            if (kept < BAG_SCENARIO_ENTRY_COUNT) {
                scenarioItems[kept++] = g_bagItems[i];
            }
#endif
            ClearItemStack(&g_bagItems[i]);
        }
    }
    for (i = 0; i < BAG_ENTRY_COUNT; i++) {
        const ItemStack* entry = &g_bagItems[i];
        i16 limit;
        i16 from;
        if (GetItemStackItem(entry) == ITEM_ID_EMPTY) {
            continue;
        }
        limit = GetItemStackLimit(GetItemStackItem(entry));
        while (GetItemStackCount(entry) < limit) {
            from = FindBagItem(GetItemStackItem(entry), BAG_SEARCH_ALL);
            if (from <= i) {
                break;
            }
            TakeFromBagEntry(from, AddToBagEntry(i, GetItemStackCount(&g_bagItems[from]), limit));
        }
    }
    for (i = 0; i < BAG_ENTRY_COUNT; i++) {
        if (GetItemStackItem(&g_bagItems[i]) != ITEM_ID_EMPTY) {
            continue;
        }
        for (j = i + 1; j < BAG_ENTRY_COUNT; j++) {
            if (GetItemStackItem(&g_bagItems[j]) != ITEM_ID_EMPTY) {
                g_bagItems[i] = g_bagItems[j];
                ClearItemStack(&g_bagItems[j]);
                break;
            }
        }
    }
    for (i = BAG_ORDINARY_ENTRY_COUNT; i < BAG_ENTRY_COUNT; i++) {
        if (GetItemStackItem(&g_bagItems[i]) != ITEM_ID_EMPTY) {
            continue;
        }
#ifdef GITEN_BUGFIX
        for (j = 0; j < kept; j++) {
#else
        for (j = 0; j < BAG_SCENARIO_ENTRY_COUNT; j++) {
#endif
            if (GetItemStackItem(&scenarioItems[j]) != ITEM_ID_EMPTY) {
                g_bagItems[i] = scenarioItems[j];
                ClearItemStack(&scenarioItems[j]);
                break;
            }
        }
    }
#ifdef GITEN_BUGFIX
    for (i = 0; i < BAG_ORDINARY_ENTRY_COUNT; i++) {
        if (GetItemStackItem(&g_bagItems[i]) != ITEM_ID_EMPTY) {
            continue;
        }
        for (j = 0; j < kept; j++) {
            if (GetItemStackItem(&scenarioItems[j]) != ITEM_ID_EMPTY) {
                g_bagItems[i] = scenarioItems[j];
                ClearItemStack(&scenarioItems[j]);
                break;
            }
        }
    }
#endif
}

i16 TakeBagItemsFromEnd(i16 item, i16 amount) {
    i16 i;

    for (i = BAG_ENTRY_COUNT - 1; i >= 0; i--) {
        if (GetItemStackItem(&g_bagItems[i]) == item) {
            amount -= TakeFromBagEntry(i, amount);
            if (amount <= 0) {
                break;
            }
        }
    }
    return amount;
}

i16 GetBagItem(i16 index) {
    return GetItemStackItem(&g_bagItems[index]);
}

ItemStack* GetBagEntry(i16 index) {
    return &g_bagItems[index];
}

i16 GetBagEntryCount(i16 index) {
    return GetItemStackCount(&g_bagItems[index]);
}

i16 AddBagItems(i16 item, i16 count, i16 attachment, i16 detail) {
    u16 limit;
    i16 i;

    CompactBagCore();
    if (item < 1) {
        return 0;
    }
    if (GetItemKind(item) == ITEM_KIND_SCENARIO) {
        return AddScenarioBagItems(item, count);
    }
    limit = GetItemStackLimit(item);
    for (i = 0; i < BAG_ORDINARY_ENTRY_COUNT; i++) {
        count -= FillBagEntry(i, item, count, limit, attachment, detail);
        if (count <= 0) {
            break;
        }
    }
    return count;
}

i16 AddScenarioBagItems(i16 item, i16 count) {
    u16 limit = GetItemStackLimit(item);
    i16 i;

    for (i = BAG_ORDINARY_ENTRY_COUNT; i < BAG_ENTRY_COUNT; i++) {
        if (GetItemStackItem(&g_bagItems[i]) == ITEM_ID_EMPTY) {
            SetBagEntry(i, item, GEM_ITEM_INDEX_NONE);
            count -= AddToBagEntry(i, count, limit);
            if (count <= 0) {
                break;
            }
        }
    }
#ifdef GITEN_BUGFIX
    for (i = 0; i < BAG_ORDINARY_ENTRY_COUNT && count > 0; i++) {
        if (GetItemStackItem(&g_bagItems[i]) == ITEM_ID_EMPTY) {
            SetBagEntry(i, item, GEM_ITEM_INDEX_NONE);
            count -= AddToBagEntry(i, count, limit);
        }
    }
#endif
    return count;
}

i16 CountBagEntries(void) {
    i16 count = 0;
    i16 i;

    for (i = 0; i < BAG_ENTRY_COUNT; i++) {
        if (GetItemStackItem(&g_bagItems[i]) != ITEM_ID_EMPTY) {
            count++;
        }
    }
    return count;
}

ItemStack* SaveOrRestoreBag(ItemStack* buffer, i16 action) {
    i16 i;

    if (action == ITEM_STASH_SAVE) {
        if (buffer == NULL) {
            buffer = AllocCleared(BAG_ENTRY_COUNT, sizeof(ItemStack));
        }
        for (i = 0; i < BAG_ENTRY_COUNT; i++) {
            buffer[i] = g_bagItems[i];
        }
    } else if (buffer != NULL) {
        for (i = 0; i < BAG_ENTRY_COUNT; i++) {
            g_bagItems[i] = buffer[i];
        }
    }
    return buffer;
}

void CompactBag(void) {
    i16 i;
    i16 next;

    CompactBagCore();
    for (i = 0; i < BAG_ORDINARY_ENTRY_COUNT - 1; i++) {
        if (GetItemStackItem(&g_bagItems[i]) == ITEM_ID_EMPTY) {
            next = i + 1;
            if (next >= BAG_ORDINARY_ENTRY_COUNT) {
                return;
            }
            while (next < BAG_ORDINARY_ENTRY_COUNT) {
                if (GetItemStackItem(&g_bagItems[next]) != ITEM_ID_EMPTY) {
                    g_bagItems[i] = g_bagItems[next];
                    SetBagEntry(next, ITEM_ID_EMPTY, GEM_ITEM_INDEX_NONE);
                    break;
                }
                next++;
            }
            if (next >= BAG_ORDINARY_ENTRY_COUNT) {
                return;
            }
        }
    }
}

i16 TakeBagItemsAt(i16 index, i16 item, i16 amount) {
    if (GetItemStackItem(&g_bagItems[index]) == item) {
        amount -= TakeFromBagEntry(index, amount);
    }
    return TakeBagItemsFromEnd(item, amount);
}

i16 GetBagEntryDetail(i16 index) {
    return g_bagItems[index].detail;
}

i16 ReadBagEntry(i16 index, ItemSlot* slot, i16* detail) {
    slot->item = GetBagItem(index);
    if (!HasItemStackAttachment(&g_bagItems[index])) {
        slot->attachment = GEM_ITEM_INDEX_NONE;
    } else {
        slot->attachment = g_bagItems[index].attachment;
    }
    slot->quantity = 1;
    *detail = GetBagEntryDetail(index);
    return HasItemStackAttachment(&g_bagItems[index]);
}

i16 GetBagEntryAttachment(i16 index) {
    if (!HasItemStackAttachment(&g_bagItems[index])) {
        return ITEM_ID_EMPTY;
    }
    return GetGemItemBase() + g_bagItems[index].attachment;
}

i16 DetachBagEntryItem(i16 index) {
    i16 id = GetBagEntryAttachment(index);

    if (id >= 0) {
        g_bagItems[index].attachment = 0;
        g_bagItems[index].hasAttachment = false;
    }
    return id;
}

i16 AttachBagEntryItem(i16 index, i16 id) {
    i16 previous = DetachBagEntryItem(index);

    g_bagItems[index].attachment = id - GetGemItemBase();
    g_bagItems[index].hasAttachment = true;
    return previous;
}

i16 WriteBag(FILE* fp) {
    return BAG_ENTRY_COUNT - fwrite(g_bagItems, sizeof(ItemStack), BAG_ENTRY_COUNT, fp);
}

i16 ReadBag(FILE* fp) {
    return BAG_ENTRY_COUNT - fread(g_bagItems, sizeof(ItemStack), BAG_ENTRY_COUNT, fp);
}

i16 GemItemIndex(i16 id) {
    if (GetItemKind(id) == ITEM_KIND_GEM) {
        return id - s_gemItemBase;
    }
    return GEM_ITEM_INDEX_NONE;
}

i16 AddGemItemsAt(i16 index, u16 amount) {
    u16 total;

    if (index < 0 || index >= GEM_ITEM_COUNT) {
        return -1;
    }
    total = GetGemItemEntry(index)->count + amount;
    if (total > GetItemStackLimit(GetItemStackItem(GetGemItemEntry(index)))) {
        amount = GetItemStackLimit(GetItemStackItem(GetGemItemEntry(index)))
                 - GetGemItemEntry(index)->count;
    }
    GetGemItemEntry(index)->count += amount;
    return amount;
}

i16 TakeGemItemsAt(i16 index, i16 amount) {
    if (index < 0 || index >= GEM_ITEM_COUNT) {
        return -1;
    }
    if (amount > GetItemStackCount(GetGemItemEntry(index))) {
        amount = GetItemStackCount(GetGemItemEntry(index));
    }
    GetGemItemEntry(index)->count -= amount;
    return amount;
}

void ResetGemItems(i16 base) {
    i16 i;

    s_gemItemBase = base;
    for (i = 0; i < GEM_ITEM_COUNT; i++) {
        GetGemItemEntry(i)->item = i + base;
        GetGemItemEntry(i)->count = 0;
    }
}

i16 AddGemItems(i16 id, u16 amount) {
    i16 index = id - s_gemItemBase;
    if (index >= 0 && index < GEM_ITEM_COUNT) {
        return AddGemItemsAt(index, amount);
    }
    return -1;
}

i16 TakeGemItems(i16 id, i16 amount) {
    i16 index = id - s_gemItemBase;
    if (index >= 0 && index < GEM_ITEM_COUNT) {
        return TakeGemItemsAt(index, amount);
    }
    return -1;
}

i16 CountGemItemsAt(i16 index) {
    if (index >= 0 && index < GEM_ITEM_COUNT) {
        return GetItemStackCount(GetGemItemEntry(index));
    }
    return -1;
}

i16 CountGemItems(i16 id) {
    i16 index = id - s_gemItemBase;
    if (index >= 0 && index < GEM_ITEM_COUNT) {
        return CountGemItemsAt(index);
    }
    return -1;
}

i16 GetGemItemBase(void) {
    return s_gemItemBase;
}

ItemStack* SaveGemItems(ItemStack* buffer) {
    i16 i;

    if (buffer == NULL) {
        buffer = AllocCleared(1, sizeof(g_gemItems));
    }
    for (i = 0; i < GEM_ITEM_COUNT; i++) {
        buffer[i] = *GetGemItemEntry(i);
    }
    return buffer;
}

ItemStack* RestoreGemItems(ItemStack* buffer) {
    i16 i;

    if (buffer != NULL) {
        for (i = 0; i < GEM_ITEM_COUNT; i++) {
            *GetGemItemEntry(i) = buffer[i];
        }
    }
    return buffer;
}

i16 WriteGemItems(FILE* fp) {
    return GEM_ITEM_COUNT - fwrite(g_gemItems, sizeof(ItemStack), GEM_ITEM_COUNT, fp);
}

i16 ReadGemItems(FILE* fp) {
    return GEM_ITEM_COUNT - fread(g_gemItems, sizeof(ItemStack), GEM_ITEM_COUNT, fp);
}

void ApplyItemEffect(i16 item, CharacterCore* user, CharacterCore* target) {
    s_usedItem = *GetLoadedRecord(item);
    switch (s_usedItem.kind) {
        case ITEM_KIND_RESTORATIVE:
            UseRestoreItem(user, target);
            break;
        case ITEM_KIND_ATTACK:
            UseAttackItem(user, target);
            break;
        case 5:
            UseKind5Item(user, target);
            break;
        case 6:
        case ITEM_KIND_SOFTWARE:
        case ITEM_KIND_KEYCARD:
        case ITEM_KIND_GEM:
        case ITEM_KIND_SCENARIO:
        case ITEM_KIND_WEAPON:
        case ITEM_KIND_GUN:
        case ITEM_KIND_AMMO:
        case ITEM_KIND_FULL_BODY_ARMOR:
        case ITEM_KIND_HEAD_ARMOR:
        case ITEM_KIND_BODY_ARMOR:
        case ITEM_KIND_ARM_ARMOR:
        case ITEM_KIND_LEG_ARMOR:
        case ITEM_KIND_ACCESSORY:
            UseInertItem(user, target);
            break;
    }
}

void UseRestoreItem(CharacterCore* user, CharacterCore* target) {
    i16 mp;
    i16 hp;
    i16 result;

    g_statusCondition = INFLICT_NONE;
    mp = ComputeRestoreAmount(s_usedItem.params[8], user, target->pools.mp.max);
    g_mpChange = mp;
    hp = ComputeRestoreAmount(s_usedItem.params[7], user, target->pools.hp.max);
    if (hp != 0) {
        user->lastChange = hp;
    } else {
        user->lastChange = mp;
    }
    g_hpChange = hp;
    result = ApplyRestoreEffect(s_usedItem.params[9], hp, target, mp);
    user->lastChange = target->lastChange;
    g_actionResult = result;
    user->pickNoEffect = true;
    user->result = result;
    g_pendingCondition = s_usedItem.params[10];
    if (g_pendingCondition != 0 && RestoreEffectAllowsCondition(result)
        && !IsConditionResisted(target, g_pendingCondition)) {
        g_statusCondition = g_pendingCondition;
        InflictCondition(g_pendingCondition, target);
    }
}

void UseAttackItem(CharacterCore* user, CharacterCore* target) {
    user->result = 0;
    ResetActionOutcome();
    if (GetItemDamagePower(&s_usedItem) == 0) {
        user->lastChange = 0;
        if (g_targetId >= 0 && IsFieldModeAtLeast(false)) {
            if (GetItemInflictedCondition(&s_usedItem) >= 0x21
                || IsFieldConditionRestricted(GetItemInflictedCondition(&s_usedItem))) {
                return;
            }
        }
        if (RollItemHit(user, target, false) > 0) {
            g_statusCondition = GetItemInflictedCondition(&s_usedItem);
            if (g_statusCondition != INFLICT_NONE) {
                InflictCondition(g_statusCondition, target);
            }
        }
    } else {
        g_hpChange = GetItemHitPower(&s_usedItem);
        user->lastChange = g_hpChange;
        RunItemAttack(user, target);
    }
}

static __inline void SetInertItemOutcome(CharacterCore* user, CharacterCore* target) {
    ResetActionOutcome();
    user->result = 0;
    user->pickNoEffect = true;
    target->pickNoEffect = true;
}

void UseKind5Item(CharacterCore* user, CharacterCore* target) {
    SetInertItemOutcome(user, target);
}

void UseInertItem(CharacterCore* user, CharacterCore* target) {
    SetInertItemOutcome(user, target);
}

void AddItemStatPoints(i16 item, i16* stats) {
    i16 code;

    if (item == ITEM_ID_NONE || item == ITEM_ID_EMPTY) {
        return;
    }
    DecodeItemRecord(&g_loadedItem, item);
    if (GetItemEquipCode(&g_loadedItem) < 0 && g_loadedItem.kind != ITEM_KIND_GEM) {
        return;
    }
    code = g_loadedItem.kind != ITEM_KIND_GEM ? GetItemPassiveEffectCode(&g_loadedItem)
                                              : GetGemPassiveEffectCode(&g_loadedItem);
    switch (code) {
        case ITEM_PASSIVE_INTUITION_POINT:
        case ITEM_PASSIVE_MENTAL_STRENGTH_POINT:
        case ITEM_PASSIVE_MAGIC_POINT:
        case ITEM_PASSIVE_INTELLIGENCE_POINT:
        case ITEM_PASSIVE_PROTECTION_POINT:
        case ITEM_PASSIVE_STRENGTH_POINT:
        case ITEM_PASSIVE_VITALITY_POINT:
        case ITEM_PASSIVE_AGILITY_POINT:
        case ITEM_PASSIVE_DEXTERITY_POINT:
        case ITEM_PASSIVE_CHARM_POINT:
        case ITEM_PASSIVE_FORTUNE_POINT:
            stats[GetGemPassiveEffectCode(&g_loadedItem) - 1]++;
            break;
        case ITEM_PASSIVE_STRENGTH_CHARM_POINTS:
            stats[STAT_STRENGTH]++;
            stats[STAT_CHARM]++;
            break;
        case ITEM_PASSIVE_VITALITY_MENTAL_STRENGTH_POINTS:
            stats[STAT_VITALITY]++;
            stats[STAT_MENTAL_STRENGTH]++;
            break;
        case ITEM_PASSIVE_INTUITION_AGILITY_POINTS:
            stats[STAT_INTUITION]++;
            stats[STAT_AGILITY]++;
            break;
        case ITEM_PASSIVE_MAGIC_PROTECTION_POINTS:
            stats[STAT_MAGIC]++;
            stats[STAT_PROTECTION]++;
            break;
        case ITEM_PASSIVE_INTELLIGENCE_DEXTERITY_POINTS:
            stats[STAT_INTELLIGENCE]++;
            stats[STAT_DEXTERITY]++;
            break;
        case ITEM_PASSIVE_STRENGTH_VITALITY_MENTAL_STRENGTH_POINTS:
            stats[STAT_STRENGTH]++;
            stats[STAT_VITALITY]++;
            stats[STAT_MENTAL_STRENGTH]++;
            break;
        case ITEM_PASSIVE_MENTAL_STRENGTH_PLUS_4:
            stats[STAT_MENTAL_STRENGTH] += 4;
            break;
        case ITEM_PASSIVE_INTELLIGENCE_PLUS_3:
            stats[STAT_INTELLIGENCE] += 3;
            break;
        case ITEM_PASSIVE_PROTECTION_PLUS_1:
            stats[STAT_PROTECTION]++;
            break;
        case ITEM_PASSIVE_PROTECTION_PLUS_2:
            stats[STAT_PROTECTION] += 2;
            break;
        case ITEM_PASSIVE_AGILITY_MINUS_10:
            stats[STAT_AGILITY] -= 10;
            break;
        case ITEM_PASSIVE_CHARM_PLUS_2:
            stats[STAT_CHARM] += 2;
            break;
        case ITEM_PASSIVE_CHARM_PLUS_4:
            stats[STAT_CHARM] += 4;
            break;
        case ITEM_PASSIVE_CHARM_MINUS_3:
            stats[STAT_CHARM] -= 3;
            break;
        case ITEM_PASSIVE_INTUITION_PLUS_1:
            stats[STAT_INTUITION]++;
            break;
        case ITEM_PASSIVE_AGILITY_PLUS_3:
            stats[STAT_AGILITY] += 3;
            break;
    }
}

void AddItemStatBonuses(i16 item, i16* bonuses, i16 indexed) {
    if (indexed && item != ITEM_ID_EMPTY) {
        item += GetGemItemBase();
    }
    if (item == ITEM_ID_NONE || item == ITEM_ID_EMPTY) {
        return;
    }
    DecodeItemRecord(&g_loadedItem, item);
    if (GetItemEquipCode(&g_loadedItem) < 0) {
        return;
    }
    switch (g_loadedItem.kind) {
        case ITEM_KIND_WEAPON:
        case ITEM_KIND_FULL_BODY_ARMOR:
        case ITEM_KIND_HEAD_ARMOR:
        case ITEM_KIND_BODY_ARMOR:
        case ITEM_KIND_ARM_ARMOR:
        case ITEM_KIND_LEG_ARMOR:
        case ITEM_KIND_ACCESSORY:
            bonuses[BATTLE_STAT_WEAPON_POWER] += GetItemAttackPower(&g_loadedItem);
            bonuses[BATTLE_STAT_WEAPON_DEFENSE] += GetItemDefensePower(&g_loadedItem);
            bonuses[BATTLE_STAT_WEAPON_ACCURACY] +=
                GetItemRecordPhysicalAccuracyBonus(&g_loadedItem);
            bonuses[BATTLE_STAT_WEAPON_EVASION] += GetItemRecordPhysicalEvasionBonus(&g_loadedItem);
            bonuses[BATTLE_STAT_MAGIC_POWER] += GetItemRecordMagicPowerBonus(&g_loadedItem);
            bonuses[BATTLE_STAT_MAGIC_DEFENSE] += GetItemRecordMagicDefenseBonus(&g_loadedItem);
            bonuses[BATTLE_STAT_MAGIC_ACCURACY] += GetItemRecordMagicAccuracyBonus(&g_loadedItem);
            break;
        case ITEM_KIND_GUN:
        case ITEM_KIND_AMMO:
            bonuses[BATTLE_STAT_GUN_POWER] += GetItemAttackPower(&g_loadedItem);
            bonuses[BATTLE_STAT_GUN_DEFENSE] += GetItemDefensePower(&g_loadedItem);
            bonuses[BATTLE_STAT_GUN_ACCURACY] += GetItemRecordPhysicalAccuracyBonus(&g_loadedItem);
            bonuses[BATTLE_STAT_GUN_EVASION] += GetItemRecordPhysicalEvasionBonus(&g_loadedItem);
            bonuses[BATTLE_STAT_MAGIC_POWER] += GetItemRecordMagicPowerBonus(&g_loadedItem);
            bonuses[BATTLE_STAT_MAGIC_DEFENSE] += GetItemRecordMagicDefenseBonus(&g_loadedItem);
            bonuses[BATTLE_STAT_MAGIC_ACCURACY] += GetItemRecordMagicAccuracyBonus(&g_loadedItem);
            break;
    }
    switch (GetItemPassiveEffectCode(&g_loadedItem)) {
        case ITEM_PASSIVE_WEAPON_POWER_5:
            bonuses[BATTLE_STAT_WEAPON_POWER] += 5;
            break;
        case ITEM_PASSIVE_WEAPON_POWER_10:
            bonuses[BATTLE_STAT_WEAPON_POWER] += 10;
            break;
        case ITEM_PASSIVE_WEAPON_POWER_20:
            bonuses[BATTLE_STAT_WEAPON_POWER] += 20;
            break;
        case ITEM_PASSIVE_WEAPON_POWER_30:
            bonuses[BATTLE_STAT_WEAPON_POWER] += 30;
            break;
        case ITEM_PASSIVE_WEAPON_ACCURACY_20:
            bonuses[BATTLE_STAT_WEAPON_ACCURACY] += 20;
            break;
        case ITEM_PASSIVE_GUN_ACCURACY_20:
            bonuses[BATTLE_STAT_GUN_ACCURACY] += 20;
            break;
        case ITEM_PASSIVE_WEAPON_ACCURACY_BONUS:
            bonuses[BATTLE_STAT_WEAPON_ACCURACY] +=
                GetItemRecordPhysicalAccuracyBonus(&g_loadedItem);
            break;
        case ITEM_PASSIVE_MAGIC_EVASION_4:
            bonuses[BATTLE_STAT_MAGIC_EVASION] += 4;
            break;
        case ITEM_PASSIVE_MAGIC_EVASION_20:
            bonuses[BATTLE_STAT_MAGIC_EVASION] += 20;
            break;
        case ITEM_PASSIVE_DEFENSE_10:
            bonuses[BATTLE_STAT_WEAPON_DEFENSE] += 10;
            bonuses[BATTLE_STAT_GUN_DEFENSE] += 10;
            break;
        case ITEM_PASSIVE_DEFENSE_20:
            bonuses[BATTLE_STAT_WEAPON_DEFENSE] += 20;
            bonuses[BATTLE_STAT_GUN_DEFENSE] += 20;
            break;
        case ITEM_PASSIVE_MAGIC_DEFENSE_15:
            bonuses[BATTLE_STAT_MAGIC_DEFENSE] += 15;
            break;
    }
}

i16 SumEquippedMagicDefenseBonus(CharacterCore* character, u8 groups) {
    i16 total = 0;
    if (groups & 1) {
        total += GetItemMagicDefenseBonus(GetCharacterEquipment(character)[EQUIP_SLOT_HEAD].item);
        total += GetItemMagicDefenseBonus(GetCharacterEquipment(character)[EQUIP_SLOT_BODY].item);
        total += GetItemMagicDefenseBonus(GetCharacterEquipment(character)[EQUIP_SLOT_ARMS].item);
        total += GetItemMagicDefenseBonus(GetCharacterEquipment(character)[EQUIP_SLOT_LEGS].item);
        total +=
            GetItemMagicDefenseBonus(GetCharacterEquipment(character)[EQUIP_SLOT_ACCESSORY].item);
    }
    if (groups & 2) {
        total += GetItemMagicDefenseBonus(GetCharacterEquipment(character)[EQUIP_SLOT_WEAPON].item);
        total += GetItemMagicDefenseBonus(GetCharacterEquipment(character)[EQUIP_SLOT_GUN].item);
        total += GetItemMagicDefenseBonus(GetCharacterEquipment(character)[EQUIP_SLOT_AMMO].item);
    }
    return total;
}

i16 GetItemMagicDefenseBonus(i16 item) {
    if (item == ITEM_ID_NONE || item == ITEM_ID_EMPTY) {
        return 0;
    }
    DecodeItemRecord(&g_loadedItem, item);
    return GetItemRecordMagicDefenseBonus(&g_loadedItem);
}

i16 GetItemMagicAccuracyBonus(i16 item) {
    if (item == ITEM_ID_NONE || item == ITEM_ID_EMPTY) {
        return 0;
    }
    return GetItemRecordMagicAccuracyBonus(DecodeItemRecord(&g_loadedItem, item));
}

i16 GetItemPhysicalEvasionBonus(i16 item) {
    if (item == ITEM_ID_NONE || item == ITEM_ID_EMPTY) {
        return 0;
    }
    return GetItemRecordPhysicalEvasionBonus(DecodeItemRecord(&g_loadedItem, item));
}

i16 GetItemMagicPowerBonus(i16 item) {
    if (item == ITEM_ID_NONE || item == ITEM_ID_EMPTY) {
        return 0;
    }
    return GetItemRecordMagicPowerBonus(DecodeItemRecord(&g_loadedItem, item));
}

// clang-format off
enum {
    EQUIPMENT_RESISTANCE_ATTRIBUTE_COUNT = 10
};

enum {
    ITEM_RESISTANCE_MULTIPLIER_CODE_FIRST = 0x40,
    ITEM_RESISTANCE_MULTIPLIER_CODE_COUNT = 40,
    ITEM_RESISTANCE_MULTIPLIER_VARIANT_COUNT = 4,
    ITEM_RESISTANCE_MULTIPLIER_FIRST_BOOST_VARIANT = 2
};

enum {
    EQUIPMENT_RESISTANCE_MULTIPLIER_STEP = 50,
    EQUIPMENT_RESISTANCE_MULTIPLIER_FULL = 100
};
// clang-format on

static __inline i16 ClampEquipmentResistanceRate(i32 value) {
    if (value < SHRT_MIN) {
        value = SHRT_MIN;
    } else if (value > SHRT_MAX) {
        value = SHRT_MAX;
    }
    return value;
}

void ApplyItemResistanceMultiplier(i16 item, i16* multipliers) {
    i16 effectOffset;
    i16 attributeIndex;
    i16 multiplierStep;
    i16 multiplier;
    i32 value;

    if (item < 1) {
        return;
    }
    DecodeItemRecord(&g_loadedItem, item);
    if (GetItemEquipCode(&g_loadedItem) < 0) {
        return;
    }
    effectOffset = GetItemPassiveEffectCode(&g_loadedItem) - ITEM_RESISTANCE_MULTIPLIER_CODE_FIRST;
    if (effectOffset < 0 || effectOffset >= ITEM_RESISTANCE_MULTIPLIER_CODE_COUNT) {
        return;
    }
    multiplierStep = effectOffset % ITEM_RESISTANCE_MULTIPLIER_VARIANT_COUNT;
    attributeIndex = effectOffset / ITEM_RESISTANCE_MULTIPLIER_VARIANT_COUNT;
    if (multiplierStep >= ITEM_RESISTANCE_MULTIPLIER_FIRST_BOOST_VARIANT) {
        multiplierStep++;
    }
    multiplier = multiplierStep * EQUIPMENT_RESISTANCE_MULTIPLIER_STEP;
    value = multiplier * multipliers[attributeIndex] / EQUIPMENT_RESISTANCE_MULTIPLIER_FULL;
    multipliers[attributeIndex] = ClampEquipmentResistanceRate(value);
}

i16 ScaleResistanceByEquipment(CharacterCore* character, i16 resistance, i16 attribute) {
    i16 multipliers[EQUIPMENT_RESISTANCE_ATTRIBUTE_COUNT];
    i32 value;
    i16 i;

    if (attribute < 0 || attribute >= EQUIPMENT_RESISTANCE_ATTRIBUTE_COUNT) {
        return resistance;
    }
    if (resistance < 1) {
        return resistance;
    }
    for (i = 0; i < EQUIPMENT_RESISTANCE_ATTRIBUTE_COUNT; i++) {
        multipliers[i] = EQUIPMENT_RESISTANCE_MULTIPLIER_FULL;
    }
    ApplyItemResistanceMultiplier(
        GetCharacterEquipment(character)[EQUIP_SLOT_HEAD].item,
        multipliers
    );
    ApplyItemResistanceMultiplier(
        GetCharacterEquipment(character)[EQUIP_SLOT_BODY].item,
        multipliers
    );
    ApplyItemResistanceMultiplier(
        GetCharacterEquipment(character)[EQUIP_SLOT_ARMS].item,
        multipliers
    );
    ApplyItemResistanceMultiplier(
        GetCharacterEquipment(character)[EQUIP_SLOT_LEGS].item,
        multipliers
    );
    ApplyItemResistanceMultiplier(
        GetCharacterEquipment(character)[EQUIP_SLOT_ACCESSORY].item,
        multipliers
    );
    ApplyItemResistanceMultiplier(
        GetCharacterEquipment(character)[EQUIP_SLOT_WEAPON].item,
        multipliers
    );
    ApplyItemResistanceMultiplier(
        GetCharacterEquipment(character)[EQUIP_SLOT_GUN].item,
        multipliers
    );
    ApplyItemResistanceMultiplier(
        GetCharacterEquipment(character)[EQUIP_SLOT_AMMO].item,
        multipliers
    );
    value = multipliers[attribute] * resistance / EQUIPMENT_RESISTANCE_MULTIPLIER_FULL;
    return ClampEquipmentResistanceRate(value);
}

b16 ItemGuardsAttackAttribute(i16 item, i16 attribute) {
    if (item < 1) {
        return false;
    }
    DecodeItemRecord(&g_loadedItem, item);
    if (GetItemEquipCode(&g_loadedItem) < 0) {
        return false;
    }
    if (attribute >= ATTACK_ATTRIBUTE_FIRE && attribute <= ATTACK_ATTRIBUTE_ELECTRIC
        && attribute == GetEquipmentAttribute(&g_loadedItem)) {
        return true;
    }
    return false;
}

i16 CountEquippedAttributeGuards(CharacterCore* character, i16 attribute) {
    i16 count;

    if (attribute < 0 || attribute >= EQUIPMENT_RESISTANCE_ATTRIBUTE_COUNT) {
        return 0;
    }
    count = ItemGuardsAttackAttribute(
        GetCharacterEquipment(character)[EQUIP_SLOT_HEAD].item,
        attribute
    );
    count += ItemGuardsAttackAttribute(
        GetCharacterEquipment(character)[EQUIP_SLOT_BODY].item,
        attribute
    );
    count += ItemGuardsAttackAttribute(
        GetCharacterEquipment(character)[EQUIP_SLOT_ARMS].item,
        attribute
    );
    count += ItemGuardsAttackAttribute(
        GetCharacterEquipment(character)[EQUIP_SLOT_LEGS].item,
        attribute
    );
    count += ItemGuardsAttackAttribute(
        GetCharacterEquipment(character)[EQUIP_SLOT_ACCESSORY].item,
        attribute
    );
    count += ItemGuardsAttackAttribute(
        GetCharacterEquipment(character)[EQUIP_SLOT_WEAPON].item,
        attribute
    );
    count +=
        ItemGuardsAttackAttribute(GetCharacterEquipment(character)[EQUIP_SLOT_GUN].item, attribute);
    count += ItemGuardsAttackAttribute(
        GetCharacterEquipment(character)[EQUIP_SLOT_AMMO].item,
        attribute
    );
    return count;
}

PoolRegen ApplyEquipmentRegen(CharacterCore* character) {
    PoolRegen regen;

    regen.hp = 0;
    regen.mp = 0;
    AddItemRegen(GetCharacterEquipment(character)[EQUIP_SLOT_HEAD].item, &regen);
    AddItemRegen(GetCharacterEquipment(character)[EQUIP_SLOT_BODY].item, &regen);
    AddItemRegen(GetCharacterEquipment(character)[EQUIP_SLOT_ARMS].item, &regen);
    AddItemRegen(GetCharacterEquipment(character)[EQUIP_SLOT_LEGS].item, &regen);
    AddItemRegen(GetCharacterEquipment(character)[EQUIP_SLOT_ACCESSORY].item, &regen);
    AddItemRegen(GetCharacterEquipment(character)[EQUIP_SLOT_WEAPON].item, &regen);
    AddItemRegen(GetCharacterEquipment(character)[EQUIP_SLOT_GUN].item, &regen);
    AddItemRegen(GetCharacterEquipment(character)[EQUIP_SLOT_AMMO].item, &regen);
    if (GetFatalCondition(GetCharacterConditions(character)) == CONDITION_LIST_NO_MATCH) {
        FillPool(GetCharacterHpPool(character), regen.hp, POOL_FILL_TO_DOUBLE_MAX);
        FillPool(GetCharacterMpPool(character), regen.mp, POOL_FILL_TO_DOUBLE_MAX);
    }
    return regen;
}

void AddItemRegen(i16 item, PoolRegen* regen) {
    if (item < 1) {
        return;
    }
    DecodeItemRecord(&g_loadedItem, item);
    if (GetItemEquipCode(&g_loadedItem) < 0) {
        return;
    }
    switch (GetItemPassiveEffectCode(&g_loadedItem)) {
        case ITEM_PASSIVE_HP_REGEN_1:
            regen->hp += 1;
            break;
        case ITEM_PASSIVE_HP_REGEN_2:
            regen->hp += 2;
            break;
        case ITEM_PASSIVE_HP_REGEN_3:
            regen->hp += 3;
            break;
        case ITEM_PASSIVE_HP_REGEN_5:
            regen->hp += 5;
            break;
        case ITEM_PASSIVE_MP_REGEN_1:
            regen->mp += 1;
            break;
    }
}

i16 ResolveInflictedCondition(i16 code, CharacterCore* target) {
    i16 condition = CONDITION_NONE;
    i16 roll;

    switch (code) {
        case INFLICT_NONE:
            break;
        case CONDITION_DEAD:
        case CONDITION_DYING:
        case CONDITION_COLLAPSE:
        case CONDITION_STONE:
        case CONDITION_PARALYSIS:
        case CONDITION_FREEZE:
        case CONDITION_POSSESSION:
        case CONDITION_ZOMBIE:
        case CONDITION_CURSE:
        case CONDITION_STUN:
        case CONDITION_SUFFOCATION:
        case CONDITION_BIND:
        case CONDITION_SLEEP:
        case CONDITION_PANIC:
        case CONDITION_POISON:
        case CONDITION_HALLUCINATION:
        case CONDITION_CHARM:
        case CONDITION_CONFUSION:
        case CONDITION_DANCE:
        case CONDITION_SHOCK:
        case CONDITION_ICE:
        case CONDITION_BURN:
        case CONDITION_BLIND:
        case CONDITION_MAGIC_SEAL:
        case CONDITION_DOZE:
        case CONDITION_BERSERK:
        case CONDITION_HIGH:
        case CONDITION_HAPPY:
        case CONDITION_TIPSY:
        case CONDITION_DRUNK:
        case CONDITION_SLIME:
        case CONDITION_SEVERE_POISON:
        case CONDITION_VAMPIRE:
        case CONDITION_INJURY:
            condition = code;
            break;
        case INFLICT_CHARM_UNLESS_ALIGNED_B_POSITIVE:
            if (GetAlignmentClassB(target) <= ALIGNMENT_NEUTRAL) {
                condition = CONDITION_CHARM;
            }
            break;
        case INFLICT_TIPSY_BY_HALF:
            if (RandomUpTo(100) < 50) {
                condition = CONDITION_TIPSY;
            }
            break;
        case INFLICT_PARALYSIS_OR_TIPSY:
            if (GetDemonClass(target->id) == DEMON_CLASS_KIZOKU) {
                condition = CONDITION_PARALYSIS;
            } else if (RandomUpTo(100) < 50) {
                condition = CONDITION_TIPSY;
            }
            break;
        case INFLICT_HIGH_HALLUCINATION_OR_BERSERK:
            roll = RandomUpTo(3);
            if (roll <= 1) {
                condition = CONDITION_HIGH;
            } else {
                condition = roll == 2 ? CONDITION_HALLUCINATION : CONDITION_BERSERK;
            }
            break;
        case INFLICT_DRUNK_OR_TIPSY:
            condition = RandomUpTo(100) >= 75 ? CONDITION_DRUNK : CONDITION_TIPSY;
            break;
        case INFLICT_DYING_OR_DEAD:
            condition = RandomUpTo(100) < 75 ? CONDITION_DYING : CONDITION_DEAD;
            break;
        case INFLICT_HIGH_OR_ASH:
            condition = RandomUpTo(100) < 75 ? CONDITION_HIGH : CONDITION_ASH;
            break;
        case INFLICT_DEAD_BY_HALF:
            if (RandomUpTo(100) < 50) {
                condition = CONDITION_DEAD;
            }
            break;
        case INFLICT_PANIC_UNLESS_ALIGNED_B_NEGATIVE:
            if (GetAlignmentClassB(target) != ALIGNMENT_NEGATIVE) {
                condition = CONDITION_PANIC;
            }
            break;
    }
    return condition;
}

void InflictCondition(i16 code, CharacterCore* target) {
    b16 had = HasCondition(GetCharacterConditions(target), CONDITION_ZOMBIE);
    i16 condition = ResolveInflictedCondition(code, target);

    if (condition >= 1) {
        AddCondition(GetCharacterConditions(target), condition);
    }
    if (HasCondition(GetCharacterConditions(target), CONDITION_ZOMBIE) && !had) {
        UpdateStatTotals(&target->stats);
        RecalcDerivedStats(target);
        ResetBattleStatsToBase(target);
    }
}

i16 IsConditionResisted(CharacterCore* target, i16 code) {
    i16 condition = ResolveInflictedCondition(code, target);
    i16 resisted;

    if (condition < 1) {
        return 1;
    }
    resisted = ItemResistsCondition(GetCharacterEquipment(target)[EQUIP_SLOT_HEAD].item, condition);
    resisted |=
        ItemResistsCondition(GetCharacterEquipment(target)[EQUIP_SLOT_BODY].item, condition);
    resisted |=
        ItemResistsCondition(GetCharacterEquipment(target)[EQUIP_SLOT_ARMS].item, condition);
    resisted |=
        ItemResistsCondition(GetCharacterEquipment(target)[EQUIP_SLOT_LEGS].item, condition);
    resisted |=
        ItemResistsCondition(GetCharacterEquipment(target)[EQUIP_SLOT_ACCESSORY].item, condition);
    resisted |=
        ItemResistsCondition(GetCharacterEquipment(target)[EQUIP_SLOT_WEAPON].item, condition);
    resisted |= ItemResistsCondition(GetCharacterEquipment(target)[EQUIP_SLOT_GUN].item, condition);
    resisted |=
        ItemResistsCondition(GetCharacterEquipment(target)[EQUIP_SLOT_AMMO].item, condition);
    return resisted;
}

b16 ItemResistsCondition(i16 item, i16 condition) {
    if (item < 1) {
        return false;
    }
    DecodeItemRecord(&g_loadedItem, item);
    if (GetItemEquipCode(&g_loadedItem) < 0) {
        return false;
    }
    switch (GetItemPassiveEffectCode(&g_loadedItem)) {
        case ITEM_PASSIVE_RESIST_STONE:
            if (condition == CONDITION_STONE) {
                return true;
            }
            break;
        case ITEM_PASSIVE_RESIST_PARALYSIS:
            if (condition == CONDITION_PARALYSIS) {
                return true;
            }
            break;
        case ITEM_PASSIVE_RESIST_FREEZE_ICE:
            if (condition == CONDITION_FREEZE || condition == CONDITION_ICE) {
                return true;
            }
            break;
        case ITEM_PASSIVE_RESIST_BIND:
            if (condition == CONDITION_BIND) {
                return true;
            }
            break;
        case ITEM_PASSIVE_RESIST_SLEEP:
            if (condition == CONDITION_DOZE || condition == CONDITION_SLEEP) {
                return true;
            }
            break;
        case ITEM_PASSIVE_RESIST_MENTAL:
            if (condition == CONDITION_CONFUSION || condition == CONDITION_HAPPY
                || condition == CONDITION_HALLUCINATION) {
                return true;
            }
            break;
        case ITEM_PASSIVE_RESIST_HAPPY:
            if (condition == CONDITION_HAPPY) {
                return true;
            }
            break;
        case ITEM_PASSIVE_RESIST_HALLUCINATION:
            if (condition == CONDITION_HALLUCINATION) {
                return true;
            }
            break;
        case ITEM_PASSIVE_RESIST_PANIC:
            if (condition == CONDITION_PANIC) {
                return true;
            }
            break;
        case ITEM_PASSIVE_RESIST_POISON:
            if (condition == CONDITION_POISON || condition == CONDITION_SEVERE_POISON) {
                return true;
            }
            break;
        case ITEM_PASSIVE_RESIST_SHOCK:
            if (condition == CONDITION_SHOCK) {
                return true;
            }
            break;
        case ITEM_PASSIVE_RESIST_BURN:
            if (condition == CONDITION_BURN) {
                return true;
            }
            break;
        case ITEM_PASSIVE_RESIST_MAGIC_SEAL:
            if (condition == CONDITION_MAGIC_SEAL) {
                return true;
            }
            break;
        case ITEM_PASSIVE_RESIST_INTOXICATION:
            if (condition == CONDITION_HIGH || condition == CONDITION_BERSERK
                || condition == CONDITION_TIPSY) {
                return true;
            }
            break;
        case ITEM_PASSIVE_RESIST_FIRE_AND_ICE:
            if (condition == CONDITION_BURN || condition == CONDITION_FREEZE
                || condition == CONDITION_ICE) {
                return true;
            }
            break;
    }
    return false;
}

i16 StampSpecialItem(i16 item) {
    item -= ITEM_LOVER_RIGHT_LEG;
    if (item >= 0 && item < 8) {
        g_scriptVars[0xd0 + item] = GetClockMinutes() + 42560;
        return item;
    }
    return -1;
}

i16 ExpireSpecialItem(i16 item) {
    item -= ITEM_LOVER_RIGHT_LEG;
    if (item >= 0 && item < 8) {
        if (s_timedItemFlags[item].bank < 0) {
            return item;
        }
        ModifyEventFlag(
            s_timedItemFlags[item].bank,
            s_timedItemFlags[item].index,
            BIT_CHANGE_CLEAR
        );
        return item;
    }
    return -1;
}

i16 IsSpecialItemExpired(i16 item) {
    item -= ITEM_LOVER_RIGHT_LEG;
    if (item >= 0 && item < 8) {
        return GetClockMinutes() >= g_scriptVars[0xd0 + item];
    }
    return -1;
}

i16 ExpireSpecialItems(void) {
    i16 expired = 0;
    i16 i;

    for (i = 0; i < 8; i++) {
        if (CountHeldItem(ITEM_LOVER_RIGHT_LEG + i) > 0
            && IsSpecialItemExpired(ITEM_LOVER_RIGHT_LEG + i) >= 1) {
            ExpireSpecialItem(ITEM_LOVER_RIGHT_LEG + i);
            expired++;
        }
    }
    return expired;
}

static void DiscardMenuHandler(MenuBox* menu, i16 index, i16 event);

#ifdef GITEN_BUGFIX
b32 RunBagDiscardMenu(void) {
#else
void RunBagDiscardMenu(void) {
#endif
    i16 entries[BAG_ENTRY_COUNT];
    i16 count = 0;
    MenuBox* menu;
    i16 item;
    i16 i;

    for (i = 0; i < BAG_ENTRY_COUNT; i++) {
        item = GetBagItem(i);
        if (item != ITEM_ID_EMPTY && GetItemPrice(item) != 0
            && GetItemKind(item) != ITEM_KIND_SCENARIO) {
            entries[count++] = i;
        }
    }
    menu = CreateMenuBox(NULL, 0x19, 2);
    menu->flags |= 0x1e;
    SetMenuItems(menu, 8, entries, count, DiscardMenuHandler);
    MoveMenuBox(menu, -8, -0x16);
#ifdef GITEN_BUGFIX
    if (count == 0) {
        SetTextPlaneCancelEnabled(menu->plane, 1);
        while (RunMenu(menu) != TEXT_EVENT_CANCEL) {
            WaitMenuFrame();
        }
        DestroyMenuBox(menu);
        return false;
    }
#endif
    SetTextPlaneCancelEnabled(menu->plane, 0);
    while (RunMenu(menu) != TEXT_EVENT_CHOOSE) {
        WaitMenuFrame();
    }
    DestroyMenuBox(menu);
    SetBagEntry(entries[g_selectedObjectId], ITEM_ID_EMPTY, GEM_ITEM_INDEX_NONE);
#ifdef GITEN_BUGFIX
    return true;
#endif
}

void WaitMenuFrame(void) {
    g_mouseLeftClick = MOUSE_CLICK_NONE;
    g_mouseRightClick = MOUSE_CLICK_NONE;
    RunFrame();
}

static void DiscardMenuHandler(MenuBox* menu, i16 index, i16 event) {
    i16* entries = menu->items.entries;

    switch (event) {
        case MENU_EVENT_DESTROY:
            break;
        case MENU_EVENT_BEGIN_PAGE:
            sprintf(g_scratchBuffer, "\203\101\203\103\203\145\203\200\215\355\217\234");
            AddMenuLine(menu->plane, g_scratchBuffer, TEXT_ATTR_DEFAULT, -1, MENU_LINE_DISABLED);
#ifdef GITEN_BUGFIX
            if (menu->itemCount == 0) {
                AddMenuLine(
                    menu->plane,
                    "\203\101\203\103\203\145\203\200\202\360\216\235"
                    "\202\277\202\253\202\352\202\334\202\271\202\361",
                    TEXT_ATTR_DEFAULT,
                    -1,
                    MENU_LINE_DISABLED
                );
            }
#endif
            break;
        case MENU_EVENT_ADD_ROW:
            sprintf(
                g_scratchBuffer,
                "%-18.18s%2d",
                GetLoadedRecordName(GetBagItem(entries[index])),
                GetBagEntryCount(entries[index])
            );
            AddMenuLine(
                menu->plane,
                g_scratchBuffer,
                TEXT_ATTR_FLAG1 | TEXT_ATTR(TEXT_COLOR_WHITE, TEXT_COLOR_RED, TEXT_COLOR_BLACK),
                index,
                MENU_LINE_NORMAL
            );
            break;
    }
}

static MenuBox* CreateGiftMenu(MenuBox* old);
static void GiftMenuHandler(MenuBox* menu, i16 index, i16 event);

b16 RunGemItemGift(void) {
    i16 pick;
    CharacterCore* actor;

    switch (GetGamePhase()) {
        case MENU_STEP_OPEN:
            SetGamePhase(MENU_STEP_RUN);
            s_giftItemBase = GetGemItemBase();
            s_giftMenu = CreateGiftMenu(s_giftMenu);
            break;
        case MENU_STEP_CLOSE:
            s_giftMenu = DestroyMenuBox(s_giftMenu);
            ReturnFromGameState();
            break;
        case MENU_STEP_RUN:
            pick = RunListMenu(s_giftMenu);
            if (pick == LIST_MENU_OPEN) {
                break;
            }
            PrevGamePhase();
            if (pick == LIST_MENU_CANCELLED) {
                break;
            }
            actor = GetFieldActorCore(GetScriptActor());
            if (actor == NULL) {
                break;
            }
            actor->familiarity =
                ClampShort(s_giftFamiliarity[g_selectedObjectId] + actor->familiarity, 0, 63);
            TakeBagItems(s_giftItemBase + g_selectedObjectId, 1);
            break;
    }
    return false;
}

static MenuBox* CreateGiftMenu(MenuBox* old) {
    MenuBox* menu = CreateMenuBox(old, 0x15, 2);

    SetMenuItems(menu, 16, NULL, GEM_ITEM_COUNT, GiftMenuHandler);
    MoveMenuBox(menu, 0x2a, 0x50);
    SetTextPlaneFirstSelectableRow(menu->plane, 0, false);
    return menu;
}

static void GiftMenuHandler(MenuBox* menu, i16 index, i16 event) {
    i16 count;

    switch (event) {
        case MENU_EVENT_DESTROY:
            break;
        case MENU_EVENT_BEGIN_PAGE:
            SetTextPlaneMenuOrigin(menu->plane, 0, 0);
            break;
        case MENU_EVENT_ADD_ROW:
            count = CountGemItemsAt(index);
            sprintf(
                g_scratchBuffer,
                "%-14.14s %2d",
                GetLoadedRecordName(index + s_giftItemBase),
                count
            );
            if (count == 0) {
                AddMenuLine(
                    menu->plane,
                    g_scratchBuffer,
                    TEXT_ATTR(TEXT_COLOR_RED, TEXT_COLOR_GREEN, TEXT_COLOR_BLACK),
                    index,
                    MENU_LINE_UNCHOOSABLE
                );
            } else {
                AddMenuLine(
                    menu->plane,
                    g_scratchBuffer,
                    TEXT_ATTR(TEXT_COLOR_WHITE, TEXT_COLOR_GREEN, TEXT_COLOR_BLACK),
                    index,
                    MENU_LINE_NORMAL
                );
            }
            break;
    }
}
