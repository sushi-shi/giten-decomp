#ifndef GITEN_GAME_ITEMMENU_H
#define GITEN_GAME_ITEMMENU_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/ItemStack.h>
#include <Ui/MenuBox.h>

struct MenuBox;

#define ITEM_STOCK_END (-1)
typedef struct ItemMenuStockTable {
    i16 count;
    u16 offsets[1];
} ItemMenuStockTable;

i16* GetItemMenuStock(i16 index);
void LoadItemMenuStock(void);
i16 CountItemMenuStock(i16 index);
i16 CopyItemMenuStock(i16 index, i16* items);
i16* AllocItemMenuStock(i16 index, i16* count);

extern i16 g_itemMenuAmmoType;

void SetItemMenuCharacter(i16 member);
void ItemMenuHandler(struct MenuBox* menu, i16 index, i16 event);
struct MenuBox* CreateItemMenu(struct MenuBox* old, ItemStackList* entries, i16 count);

i32 FormatItemMenuEntry(ItemStack entry, i32 numerator, i32 denominator);
void DrawItemMenuTotal(i16 plane, i32 total, b16 redraw, i16 line);

void AdjustItemMenuCount(struct MenuBox* menu, i16 row, i16 delta, i16 limit);

i32 ScaleItemPrice(i32 price, i32 numerator, i32 denominator, i16 count);
i32 GetItemMenuTotal(ItemStackList* list, i32 numerator, i32 denominator);
ItemStackList* CreateItemMenuEntries(i16* items, i16 count);

ItemStackList* CopyItemMenuEntries(ItemStack* entries, i16 count);

#define ITEM_MENU_ROWS 9
#define ITEM_PRICE_DIVISOR_BUY 1
#define ITEM_PRICE_DIVISOR_SELL 4
#define ITEM_MENU_TOTAL_VAR 0x11

typedef enum ItemMenuStep {
    ITEM_MENU_STEP_OPEN = 0,
    ITEM_MENU_STEP_RUN = 1,
    ITEM_MENU_STEP_CLOSE = 2
} ItemMenuStep;

typedef enum ItemMenuPhase {
    ITEM_MENU_PHASE_ENTER = 0,
    ITEM_MENU_PHASE_RUN = 1,
    ITEM_MENU_PHASE_RETURN = 2
} ItemMenuPhase;

i16 StepItemBuyMenu(i16* step);
i16 StepItemSellMenu(i16* step);
b16 RunItemBuyMenu(void);
b16 RunItemSellMenu(void);

void RefreshScriptItemMenuTotal(void);
void OpenScriptItemMenu(i16 totalVar, i16 selling);

void PollScriptItemMenu(void);
void CloseItemMenu(void);

#endif
