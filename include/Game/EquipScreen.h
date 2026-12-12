#ifndef GITEN_GAME_EQUIPSCREEN_H
#define GITEN_GAME_EQUIPSCREEN_H

#include <rva.h>

#include <EnumDomain.h>
#include <Enums.h>
#include <Game/Character.h>
#include <Ints.h>
#include <Text/TextPlane.h>
#include <Ui/MenuBox.h>

// clang-format off
typedef enum EquipPickMode {
    EQUIP_PICK_RESET = -1,
    EQUIP_PICK_PART = 0,
    EQUIP_PICK_ATTACH_TARGET = 1,
    EQUIP_PICK_CLEAR = 100
} EquipPickMode;
// clang-format on

typedef enum EquipScreenStep {
    EQUIP_STEP_PREVIEW_EQUIP = 3,
    EQUIP_STEP_EQUIP = 4,
    EQUIP_STEP_PREVIEW_REMOVE = 5,
    EQUIP_STEP_REMOVE = 6
} EquipScreenStep;

i16 RunEquipScreen(i16 key);

i16 ListEquipCandidates(i16 member, i16 anyEquipped);

MenuBox* OpenEquipMenu(i16 member, MenuBox* old);

void DrawEquipPanel(CharacterCore* member, CharacterCore* preview);

void PreviewEquipChange(i16 index, i16 fromEquipped);

i16 OpenItemInfoPlane(i16 item);

i16 DrawEquipPickRow(i16 member, i16 part, i32 attr);

extern i16 g_previousStatusStep;
extern char g_emptyBattleSkillLabel[];
extern char g_emptyEquipPickLabel[];

i16 PollEquipPart(i16 member, i16 mode);

typedef enum AttachScreenStep {
    ATTACH_STEP_OPEN_TARGET_LIST = 3,
    ATTACH_STEP_PICK_TARGET = 4,
    ATTACH_STEP_APPLY_BAG_ITEM = 5,
    ATTACH_STEP_FINISH_BAG_ITEM = 6,
    ATTACH_STEP_APPLY_EQUIPPED_ITEM = 7,
    ATTACH_STEP_FINISH_EQUIPPED_ITEM = 8
} AttachScreenStep;

i16 RunAttachScreen(i16 sub);

typedef struct AttachPage {
    TextPlaneHook prevHook;
    MenuBox* itemMenu;
    MenuBox* entryMenu;
    i16 itemBase;
    i16 plane;
    i16 resume;
    i16 entryCount;
    i16 item;
    i16 target;
    i16 redraw;
} AttachPage;

typedef struct EquipItemPage {
    MenuBox* menu;
    i16 plane;
    i16 pick;
    struct ItemStackList* list;
} EquipItemPage;

typedef struct EquipSkillPage {
    MenuBox* menu;
    i16 plane;
    i16 pick;
} EquipSkillPage;

typedef enum StatusPageDescriptionStep {
    STATUS_PAGE_SHOW_DESCRIPTION = 3,
    STATUS_PAGE_WAIT_DESCRIPTION = 4
} StatusPageDescriptionStep;

i16 RunItemPage(i16 sub);

void DrawEquipLines(CharacterCore* character, i16 x, i16 y);

i16 RunSkillPage(i16 sub);

typedef struct AttachEntry {
    i16 entry;
    i16 count;
} AttachEntry;

i16 AttachEquipItem(i16 member, i16 part, i16 index);

#endif
