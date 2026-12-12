#ifndef GITEN_UI_FIELDMENUS_H
#define GITEN_UI_FIELDMENUS_H

#include <rva.h>

#include <EnumDomain.h>
#include <Enums.h>
#include <Game/PartyAction.h>
#include <Ints.h>
#include <Ui/Menu.h>

i16 GetPickerSelection(void);

typedef enum PartyPickerMode {
    PARTY_PICKER_ALL = 0,
    PARTY_PICKER_USABLE_SKILLS = 1,
    PARTY_PICKER_HUMANS = 2
} PartyPickerMode;

enum {
    PARTY_PICKER_RESULT_CANCELLED = -2,
    PARTY_PICKER_RESULT_NONE = -1
};

enum {
    PARTY_PICKER_COMMAND_CLOSE = -1,
    PARTY_PICKER_COMMAND_CONTINUE = 0
};

i16 RunPartyPicker(i16 command);
void SetPartyPickerMode(i16 mode);
struct PartyMemberList;
MenuBox* OpenPartyPicker(struct PartyMemberList* entries);
void PartyPickerHandler(MenuBox* menu, i16 index, i16 event);

i16 CancelItemTargetMenu(i16 command);

typedef enum ItemUsePhase {
    ITEM_USE_PHASE_OPEN = 0,
    ITEM_USE_PHASE_CLOSE = 1,
    ITEM_USE_PHASE_PICK_ITEM = 2,
    ITEM_USE_PHASE_PICK_TARGET = 3,
    ITEM_USE_PHASE_DESTROY_MENU = 4,
    ITEM_USE_PHASE_PROMPT_ACTION = 5,
    ITEM_USE_PHASE_FINISH = 6
} ItemUsePhase;

b16 RunItemUse(void);
i16 FindFirstAbleMemberPosition(void);

i16 CancelFieldTargetMenu(i16 command);

typedef enum FieldSkillUsePhase {
    SKILL_USE_PHASE_START = 0,
    SKILL_USE_PHASE_CLOSE_MEMBER_PICKER = 1,
    SKILL_USE_PHASE_PICK_MEMBER = 2,
    SKILL_USE_PHASE_OPEN_SKILL_LIST = 3,
    SKILL_USE_PHASE_CLOSE_SKILL_LIST = 4,
    SKILL_USE_PHASE_PICK_SKILL = 5,
    SKILL_USE_PHASE_PICK_TARGET = 6,
    SKILL_USE_PHASE_PROMPT_ACTION = 7,
    SKILL_USE_PHASE_END = 8
} FieldSkillUsePhase;

b16 RunFieldSkillUse(void);
void SetSkillPick(i16 position);
void SetFieldSkillUser(i16 id);

i16 RunPickerMenu(MenuBox* menu);

MenuBox* ClosePickerMenu(MenuBox* menu);

MenuBox* OpenItemListMenu(void);
void ItemListMenuHandler(MenuBox* menu, i16 index, i16 event);

MenuBox* OpenMemberSkillMenu(i16 id);
void MemberSkillMenuHandler(MenuBox* menu, i16 index, i16 event);

#endif
