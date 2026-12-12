#ifndef GITEN_GAME_BATTLEEFFECT_H
#define GITEN_GAME_BATTLEEFFECT_H

#include <EnumDomain.h>
#include <Game/Character.h>
#include <Ints.h>

// clang-format off
typedef enum BattleActionResult {
    BATTLE_ACTION_MISSED = 0,
    BATTLE_ACTION_NO_EFFECT = 1,
    BATTLE_ACTION_GRAZED = 2,
    BATTLE_ACTION_SUCCESS = 3,
    BATTLE_ACTION_CRITICAL = 4,
    BATTLE_ACTION_LETHAL = 5,
    BATTLE_ACTION_IMMUNE = 6,
    BATTLE_ACTION_REFLECTED = 7,
    BATTLE_ACTION_HP_ABSORBED = 8,
    BATTLE_ACTION_MP_ABSORBED = 9,
    BATTLE_ACTION_PROTECTED = 10
} BattleActionResult;
// clang-format on

enum {
    ACTION_DRAIN_HP = 0x50,
    ACTION_DRAIN_MP = 0x70,
    ACTION_DRAIN_EXPERIENCE = 0x80
};

extern i16 g_hpChange;
extern i16 g_mpChange;
extern i16 g_effectCondition;

extern i16 g_actionResult;
extern i16 g_drainAmount;

static __inline void ResetPoolChanges(void) {
    g_hpChange = 0;
    g_mpChange = 0;
}

static __inline void ResetActionOutcome(void) {
    g_statusCondition = INFLICT_NONE;
    g_actionResult = BATTLE_ACTION_MISSED;
}

static __inline void SetResistanceResult(CharacterCore* actor, i16 result, i16 actionResult) {
    actor->result = result;
    g_actionResult = actionResult;
}

static __inline void SetFlaggedActionResult(CharacterCore* actor, i16 result) {
    g_actionResult = result;
    SetCharacterResult(actor, result, true);
}

static __inline i32 GetConditionDamageThreshold(CharacterCore* target) {
    return target->level / 2 + 1;
}

static __inline i16 SetActionResult(CharacterCore* actor, i16 result) {
    actor->result = result;
    g_actionResult = result;
    return result;
}

extern i16 g_actionId;

extern i16 g_battleOutcome;
extern i16 g_targetCount;

#endif
