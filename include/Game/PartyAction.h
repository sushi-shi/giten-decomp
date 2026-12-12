#ifndef GITEN_GAME_PARTYACTION_H
#define GITEN_GAME_PARTYACTION_H

#include <EnumDomain.h>
#include <Enums.h>
#include <Game/AttackAttribute.h>
#include <Game/AttackMode.h>
#include <Game/BattleTallyReadMode.h>
#include <Game/Character.h>
#include <Ui/MenuBox.h>

typedef enum PartyMemberPickResult {
    PARTY_MEMBER_EMPTY = -1,
    PARTY_MEMBER_UNAVAILABLE = 0,
    PARTY_MEMBER_READY = 1,
    PARTY_MEMBER_NOT_READY_LAST = PARTY_MEMBER_UNAVAILABLE
} PartyMemberPickResult;

i16 PickPartyMember(i16 index);
i16 FindPickablePartyMember(i16 index);
i16 CountPickablePartyMembers(void);
typedef enum MemberPanelState {
    MEMBER_PANEL_EMPTY = -1,
    MEMBER_PANEL_READY = 0,
    MEMBER_PANEL_UNAVAILABLE = 1,
    MEMBER_PANEL_LOW_HP = 3,
    MEMBER_PANEL_FALLEN = 4
} MemberPanelState;

i16 GetMemberPanelState(i16 member);
i16 ReadConditionActionFlags(void);
i16 GetActionCondition(CharacterCore* actor);
i16 RunConditionActionScript(CharacterCore* actor);

typedef enum CombatantSide {
    COMBATANT_SIDE_PARTY = 1,
    COMBATANT_SIDE_FIELD = 2,
    COMBATANT_SIDE_BOTH = COMBATANT_SIDE_PARTY | COMBATANT_SIDE_FIELD
} CombatantSide;
#define RANDOM_COMBATANT_NONE (-100)

i16 PickRandomCombatant(u8 sides);
typedef enum ActorActionAdjustResult {
    ACTOR_ACTION_NONE = 0,
    ACTOR_ACTION_HANDLED = 1,
    ACTOR_ACTION_ATTACK_QUEUED = 2
} ActorActionAdjustResult;

i16 PickRandomOpponentAttack(i16 id);
i16 PickRandomAllyAttack(i16 id);
i16 PickRandomAttack(i16 id);

b16 PickActorDialogue(i16 id);
b16 DelayActionSide(i16 id);
b16 ResetActionWaits(void);
b16 SwapPartyRows(void);
typedef enum ConditionAction {
    CONDITION_ACTION_IDLE = 0,
    CONDITION_ACTION_ATTACK_OPPONENT = 1,
    CONDITION_ACTION_ATTACK_ALLY = 2,
    CONDITION_ACTION_FLEE = 3,
    CONDITION_ACTION_NONE = 4,
    CONDITION_ACTION_TALK = 5,
    CONDITION_ACTION_DELAY_SIDE = 6,
    CONDITION_ACTION_RESET_WAITS = 7,
    CONDITION_ACTION_NONE_ALIAS = 8,
    CONDITION_ACTION_ATTACK_OPPONENT_ALIAS_1 = 9,
    CONDITION_ACTION_ATTACK_ALLY_ALIAS_1 = 10,
    CONDITION_ACTION_DELAY_SIDE_ALIAS = 11,
    CONDITION_ACTION_ATTACK_OPPONENT_ALIAS_2 = 12,
    CONDITION_ACTION_ATTACK_ALLY_ALIAS_2 = 13,
    CONDITION_ACTION_ATTACK_RANDOM = 14,
    CONDITION_ACTION_SWAP_ROWS = 15
} ConditionAction;

#define CONDITION_ACTION_MASK 0xf
#define CONDITION_ACTION_FLAGS_MASK 0xf0

i16 AdjustActorAction(i16 id, i16 action);

extern char g_unavailableCommandText[8];

MenuBox* OpenActorCommandMenu(i16 id);
void ActorCommandMenuHandler(MenuBox* menu, i16 index, i16 event);
i16 PollActorCommandMenu(MenuBox* menu);
i16 RunActorCommandMenu(i16 id);
b16 FormatAttackCommand(CharacterCore* actor);
b16 FormatGunCommand(CharacterCore* actor);
b16 FormatMagicCommand(CharacterCore* actor);
b16 FormatItemCommand(CharacterCore* actor);
b16 FormatCompCommand(CharacterCore* actor);
b16 FormatExtraCommand(CharacterCore* actor);
b16 FormatReturnCommand(CharacterCore* actor);
b16 FormatDefenceCommand(CharacterCore* actor);

typedef enum PanelCommandId {
    PANEL_COMMAND_NONE = -1,
    PANEL_COMMAND_FIGHT = 0,
    PANEL_COMMAND_GUN = 1,
    PANEL_COMMAND_SKILL = 2,
    PANEL_COMMAND_ITEM = 3,
    PANEL_COMMAND_DEFENCE = 4,
    PANEL_COMMAND_RETURN = 5,
    PANEL_COMMAND_DDS = 6,
    PANEL_COMMAND_STATUS = 7,
    PANEL_COMMAND_ENCOUNTER = 8
} PanelCommandId;
#define PANEL_COMMAND_ROWS 8
#define PANEL_COMMAND_COUNT 9

void FillCharacterCommands(i16* list, i16 id);

i32 ScaleActionValue(i32 value, i16 resistance, i16 multiplier);
// clang-format off
typedef enum BattleProtectionResult {
    BATTLE_PROTECTION_REFLECT_HALF = -5,
    BATTLE_PROTECTION_REFLECT = -4,
    BATTLE_PROTECTION_ABSORB_MP = -3,
    BATTLE_PROTECTION_BLOCKED = 0,
    BATTLE_PROTECTION_NORMAL = 1
} BattleProtectionResult;
// clang-format on

// clang-format off
enum {
    ATTACK_RESIST_PROTECTED = -6,
    ATTACK_RESIST_REFLECT_HALF = -5,
    ATTACK_RESIST_REFLECT = -4,
    ATTACK_RESIST_ABSORB_MP = -3,
    ATTACK_RESIST_ABSORB_HP_HALF = -2,
    ATTACK_RESIST_ABSORB_HP = -1,
    ATTACK_RESIST_IMMUNE = 0
};
// clang-format on

// clang-format off
enum {
    ATTACK_RESIST_BYTE_ABSORB_HP = 251,
    ATTACK_RESIST_BYTE_ABSORB_HP_HALF = 252,
    ATTACK_RESIST_BYTE_ABSORB_MP = 253,
    ATTACK_RESIST_BYTE_REFLECT = 254,
    ATTACK_RESIST_BYTE_REFLECT_HALF = 255
};

enum {
    ATTACK_RESIST_RATE_HALF = 50,
    ATTACK_RESIST_RATE_FULL = 100
};
// clang-format on

i16 CheckBattleProtection(CharacterCore* actor, i16 attribute, i16 mode, i16 tallyReadMode);
i16 ResolveActionResistance(
    CharacterCore* actor,
    i16 attribute,
    i16 mode,
    i16 tallyReadMode,
    b16 halfRateForSameSide
);

i16 ResolveSkillResistance(
    CharacterCore* actor,
    i16 skill,
    i16 tallyReadMode,
    b16 halfRateForSameSide,
    i16* attribute
);
i16 ResolveItemResistance(
    CharacterCore* actor,
    i16 item,
    i16 tallyReadMode,
    b16 halfRateForSameSide,
    i16* attribute
);
i16 GetPickedAttackAttribute(CharacterCore* actor, i16* condition);
void ApplyResistanceOutcome(CharacterCore* actor, i16 resistance, i32 amount);

typedef enum CombatantSideRelation {
    COMBATANT_RELATION_PARTY_PAIR = -1,
    COMBATANT_RELATION_MIXED = 0,
    COMBATANT_RELATION_FIELD_PAIR = 1
} CombatantSideRelation;

i16 GetCombatantSideRelation(void);

#endif
