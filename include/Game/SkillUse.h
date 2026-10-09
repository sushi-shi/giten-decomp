#ifndef GITEN_GAME_SKILLUSE_H
#define GITEN_GAME_SKILLUSE_H

#include <rva.h>

#include <EnumDomain.h>
#include <Enums.h>
#include <Game/ActionOutcome.h>
#include <Game/Character.h>
#include <Game/GameState.h>
#include <Game/Skill.h>
#include <Game/TargetArea.h>
#include <Ints.h>

#include <string.h>

// The member (negative id: party slot -1 - id) or field object `id` stands
// for; NULL for an object that is gone.
CharacterCore* GetCombatant(i16 id);
i16 CountUsableMemberSkills(CharacterCore* character, b16 checkCostAndArea);

// Makes field object `object` flash when `change` is not 0; 1 when it did.
b16 FlashHitObject(i16 object, i32 change);

// A combatant's map cell.
MapCoord GetCombatantCoord(i16 id);

// Resolves the actor's picked action on its target; returns the target's HP.
i16 ResolveCombatAction(void);

// Handles combatant `id` dropping from `previousHp` (defeat, knockout).
void ResolveKnockout(i16 previousHp, i16 id);

// Removes every occurrence of id and returns the remaining target count.
i16 RemoveCombatTarget(i16 id);
i16 AddCombatTarget(i16 id, i16 allowDuplicate);
i16 CountCombatTargets(void);

void SetActionOutcome(GZ_ENUM_PARAM(ActionOutcome, i16) outcome);
b32 CannotPaySkill(CharacterCore* character, SkillParameters* skill);
b32 IsSkillBlocked(CharacterCore* character, SkillParameters* skill);
b32 IsSkillIdBlocked(CharacterCore* character, i16 id);
void PaySkillCost(i16 who, i16 skill);

// NextTarget's value once the target list is empty.
#define TARGET_LIST_END (-0x8000)

// Loads the chosen skill's action values (condition, result, HP change) into
// the action globals before its prompt.
void PrepareSkillAction(void);

// The next combatant of the action's target list; 0x8000 when it is empty.
i16 NextTarget(void);

// Fills the action's target list from its area `area`, `flags` and `range`
// around `target` (for `actor`); returns the count.
// @identity-TODO: the remaining area/flag/range codes (the skill header
// bytes +5..+7 and item record bytes +0xa..+0xc) need identities.
i16 CollectTargets(
    GZ_ENUM_PARAM(TargetArea, i16) area,
    i16 flags,
    i16 range,
    i16 target,
    i16 actor
);

i16 CollectTargetsAlongLine(
    GZ_ENUM_PARAM(TargetArea, i16) area,
    i16 flags,
    i16 range,
    i16 target,
    i16 actor
);
i16 CollectTargetsInView(
    GZ_ENUM_PARAM(TargetArea, i16) area,
    i16 flags,
    i16 range,
    i16 target,
    i16 actor
);
i16 CollectTargetsAtCell(
    GZ_ENUM_PARAM(TargetArea, i16) area,
    i16 flags,
    i16 range,
    i16 target,
    i16 actor,
    i16 x,
    i16 y
);
i16 AddRelatedCombatTargets(i16 x, i16 y, i16 flags, i16 target, i16 actor);
i16 AddObjectTargetsAtCell(i16 x, i16 y);
i16 AddPartyTargetsAtCell(i16 x, i16 y);

// The zero-initialized empty skill label.
extern char g_emptySkillMenuLabel[];

void UseAttackSkill(CharacterCore* user, CharacterCore* target);
void UseRestoreSkill(CharacterCore* user, CharacterCore* target);
void UseBattleTallySkill(CharacterCore* user, CharacterCore* target);
GZ_ENUM_BEGIN_SPLIT(BattleStatEffectKind, u8)
    BATTLE_STAT_EFFECT_WEAPON_GUN_POWER = 0,
    BATTLE_STAT_EFFECT_WEAPON_GUN_ACCURACY = 1,
    BATTLE_STAT_EFFECT_WEAPON_GUN_DEFENSE = 2,
    BATTLE_STAT_EFFECT_MAGIC_ATTACK = 3,
    BATTLE_STAT_EFFECT_MAGIC_DEFENSE = 4,
    BATTLE_STAT_EFFECT_MAGIC_ALL = 5
GZ_ENUM_END_SPLIT(BattleStatEffectKind)

GZ_ENUM_CONST_BEGIN(BattleStatEffectEncoding)
    BATTLE_STAT_EFFECT_LOWER = 0x80,
    BATTLE_STAT_EFFECT_KIND_MASK = 0x7f
GZ_ENUM_CONST_END(BattleStatEffectEncoding)

void UseBattleStatSkill(CharacterCore* user, CharacterCore* target);

GZ_ENUM_CONST_BEGIN(BattleStatSkillAmountFormula)
    BATTLE_STAT_SKILL_RANDOM_PERCENT_MIN = 80,
    BATTLE_STAT_SKILL_RANDOM_PERCENT_MAX = 120
GZ_ENUM_CONST_END(BattleStatSkillAmountFormula)

#define BATTLE_STAT_SKILL_PERCENT_FACTOR 0.01

GZ_ENUM_CONST_BEGIN(BattleStatChangeLimits)
    BATTLE_STAT_CHANGE_BASE_MULTIPLIER = 4,
    BATTLE_STAT_CHANGE_CURRENT_MULTIPLIER = 2
GZ_ENUM_CONST_END(BattleStatChangeLimits)

i16 ChangeBattleStat(i16* value, i16 amount, i16 base);

#define ChangeCharacterBattleStat(character, stat, amount)                                         \
    ChangeBattleStat(                                                                              \
        &(character)->battleStatsShown[(stat)],                                                    \
        (amount),                                                                                  \
        GetBattleStatBase(character, stat)                                                         \
    )

void UseClearBattleTallySkill(CharacterCore* user, CharacterCore* target);
void UseResetBattleStatsSkill(CharacterCore* user, CharacterCore* target);

void UseFieldTravelSkill(CharacterCore* user, CharacterCore* target);
void UseSummonSkill(CharacterCore* user, CharacterCore* target);
// @identity-TODO: original category; label describes the forced success report.
void UseFieldEffectSkillAndReportSuccess(CharacterCore* user, CharacterCore* target);
void UseFieldEffectSkill(CharacterCore* user, CharacterCore* target);
void UseInertSkill(CharacterCore* user, CharacterCore* target);

// Runs the action's message script (stage 0 before, 1 after the change).
void PlayActionEffect(i16 stage);

// Removes a party member marked by Desaman, then clears the mark.
void DropFlaggedMember(i16 id);

// The battle protection or restriction stored at a combatant's tally index.
// Index 6 reflects attacks in the physical resistance column; no current
// skill record selects that slot, so the tally effect's authored name is open.
// clang-format off
GZ_ENUM_BEGIN_SPLIT(BattleTallyIndex, i16)
    BATTLE_TALLY_NONE = -1,
    BATTLE_TALLY_MAGIC_SEAL = 0,
    BATTLE_TALLY_MAGIC_REFLECT = 1,
    BATTLE_TALLY_MAGIC_REFLECT_HALF = 2,
    BATTLE_TALLY_MAGIC_MP_ABSORB = 3,
    BATTLE_TALLY_INCURABLE_CURSE = 4,
    BATTLE_TALLY_TETRAKARN = 5,
    BATTLE_TALLY_PHYSICAL_REFLECT = 6,
    BATTLE_TALLY_GUN_BLOCK = 7,
    BATTLE_TALLY_FIRE_BLOCK = 8,
    BATTLE_TALLY_ICE_BLOCK = 9,
    BATTLE_TALLY_ELECTRIC_BLOCK = 10,
    BATTLE_TALLY_EXPEL_BLOCK = 11,
    BATTLE_TALLY_DARK_BLOCK = 12,
    BATTLE_TALLY_ALL_BLOCK = 13,
    BATTLE_TALLY_MAGIC_GUN_BLOCK = 14
GZ_ENUM_END_SPLIT(BattleTallyIndex)
// clang-format on

// Remember an index and read its byte, or roll to expire a selected tally.
// Remembered expiry uses the index from the previous remember/read call.
GZ_ENUM_BEGIN_SPLIT(BattleTallyReadMode, i16)
    BATTLE_TALLY_EXPIRE_REMEMBERED = -1,
    BATTLE_TALLY_EXPIRE_SELECTED = 0,
    BATTLE_TALLY_REMEMBER_AND_READ = 1
GZ_ENUM_END_SPLIT(BattleTallyReadMode)

i16 ReadOrExpireBattleTally(
    CharacterCore* combatant,
    GZ_ENUM_PARAM(BattleTallyIndex, i16) index,
    GZ_ENUM_PARAM(BattleTallyReadMode, i16) mode
);

// Clears the first fourteen tally bytes; preserves the fifteenth.
void ClearBattleTallyPrefix(CharacterCore* combatant);

static __inline void ClearAllBattleTallies(CharacterCore* combatant) {
    i16 index;
    for (index = 0; index < sizeof(combatant->battleTally); index++) {
        SetCharacterBattleTally(combatant, index, 0);
    }
}

// Clears the fourteen-byte tally prefix, then the absorbed-damage shield.
#define ClearBattleTallyPrefixAndShield(combatant)                                                 \
    do {                                                                                           \
        ClearBattleTallyPrefix(combatant);                                                         \
        (combatant)->shield = 0;                                                                   \
    } while (0)

// Shows the knocked-out combatant's message.
void ShowKnockoutMessage(void);

// The phases of an actor's action on the field (RunBattleAction): collect its
// targets and fly its shot, show a pending prompt, resolve it on the current
// target, apply its effect and the object conditions, show knockouts, report
// a battle byte, move to
// the next living target, and end the action.
GZ_ENUM_BEGIN(BattleActionPhase)
    BATTLE_ACTION_PHASE_COLLECT_TARGETS = 0,
    BATTLE_ACTION_PHASE_PROMPT = 1,
    BATTLE_ACTION_PHASE_RESOLVE = 2,
    BATTLE_ACTION_PHASE_APPLY_EFFECT = 3,
    BATTLE_ACTION_PHASE_APPLY_CONDITIONS = 4,
    BATTLE_ACTION_PHASE_SHOW_KNOCKOUTS = 5,
    BATTLE_ACTION_PHASE_REPORT = 6,
    BATTLE_ACTION_PHASE_NEXT_TARGET = 7,
    BATTLE_ACTION_PHASE_END = 8
GZ_ENUM_END(BattleActionPhase)

b16 RunBattleAction(void);

#endif // GITEN_GAME_SKILLUSE_H
