#ifndef GITEN_UI_MENUBOX_H
#define GITEN_UI_MENUBOX_H

#include <rva.h>

#include <EnumDomain.h>
#include <Enums.h>
#include <Ints.h>
#include <Text/TextEvent.h>

struct CharacterCore;
struct MenuBox;
struct Panel;
struct ItemStackList;
struct PartyMemberList;

typedef enum ItemMenuMode {
    ITEM_MENU_MODE_SHOP = 0,
    ITEM_MENU_MODE_SCRIPT = 2
} ItemMenuMode;

typedef union MenuContext {
    u32 value;
    struct {
        i16 entry;
        i16 file;
    } script;
    struct {
        u8 priceDivisor;
        u8 mode;
        i16 totalVar;
    } item;
} MenuContext;

typedef struct MenuEntry {
    i16 restricted : 8;
    i16 value : 8;
    char* label;
} MenuEntry;

typedef struct SystemMenuEntry {
    b16 restricted;
    char* label;
} SystemMenuEntry;

typedef enum MenuEvent {
    MENU_EVENT_DESTROY = -1,
    MENU_EVENT_BEGIN_PAGE = 0,
    MENU_EVENT_ADD_ROW = 1,
    MENU_EVENT_END_PAGE = 2,
    MENU_EVENT_CONTROL = 3,
    MENU_EVENT_BEFORE_TEXT = 4,
    MENU_EVENT_AFTER_TEXT = 5,
    MENU_EVENT_BEFORE_PANEL = 6,
    MENU_EVENT_AFTER_PANEL = 7
} MenuEvent;

typedef enum MenuControl {
    MENU_CONTROL_PREVIOUS_PAGE = 0,
    MENU_CONTROL_NEXT_PAGE = 1,
    MENU_CONTROL_PREVIOUS_ROW = 2,
    MENU_CONTROL_NEXT_ROW = 3
} MenuControl;

typedef void (*MenuHandler)(struct MenuBox* menu, i16 index, i16 event);

typedef struct MenuBox {
    i16 plane;
    i16 pageRows;
    struct Panel* list;
    i16 cursor;
    i16 itemCount;
    union {
        struct CharacterCore* character;
        const void* raw;
        char** text;
        i16* entries;
        const struct MenuEntry* table;
        struct SystemMenuEntry* systemTable;
        struct ItemStackList* itemList;
        struct PartyMemberList* memberList;
        u32 tag;
    } items;
    MenuHandler handler;
    MenuContext context;
    union {
        u16 flags;
        struct {
            i16 redraw : 1;
            i16 repaintMode : 4;
        } flagBits;
    };
} MenuBox;

static __inline struct ItemStackList* GetMenuItemList(const MenuBox* menu) {
    return menu->items.itemList;
}

static __inline void RequestMenuRedraw(MenuBox* menu) {
    menu->flagBits.redraw = true;
}

MenuBox* DestroyMenuBox(MenuBox* menu);

MenuBox* CreateMenuBox(MenuBox* old, i16 window, i16 panelRows);

#define MENU_BOX_KEEP (-1)

void MoveMenuBox(MenuBox* menu, i16 x, i16 y);

void SetMenuItems(
    MenuBox* menu,
    i16 pageRows,
    const void* items,
    i16 itemCount,
    MenuHandler handler
);

i16 RunMenu(MenuBox* menu);
void DispatchMenuEvent(MenuBox* menu, i16 index, i16 event);
void BuildMenuPage(MenuBox* menu);
void PaintMenuBox(MenuBox* menu);
i16 PollMenuBox(MenuBox* menu);
b16 HandleMenuControl(MenuBox* menu, i16 control);

#endif
