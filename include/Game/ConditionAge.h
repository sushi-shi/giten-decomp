#ifndef GITEN_GAME_CONDITIONAGE_H
#define GITEN_GAME_CONDITIONAGE_H

#include <EnumDomain.h>
#include <Game/Character.h>
#include <Ints.h>

static __inline u8 GetConditionAge(ConditionSet* conditions, i16 condition) {
    return conditions->ages[condition];
}

static __inline void SetConditionAge(ConditionSet* conditions, i16 condition, u8 age) {
    conditions->ages[condition] = age;
}

// clang-format off
typedef enum EmptyPoolOutcome {
    EMPTY_POOL_UNCHANGED = 0,
    EMPTY_POOL_HP_DYING_ADDED = 1,
    EMPTY_POOL_HP_ALREADY_DYING = 2,
    EMPTY_POOL_CONDITION_ADDED = 3,
    EMPTY_POOL_BOTH_ALREADY_DYING = 4
} EmptyPoolOutcome;
// clang-format on

i16 AgeConditions(ConditionSet* conditions, i16 amount);
b16 AgeCondition(i16 amount, ConditionSet* conditions, i16 condition);
i16 RecoverConditions(CharacterCore* character);
b16 RecoverCondition(CharacterCore* character, i16 condition);
i16 ApplyEmptyPools(CharacterCore* character);
i16 EscalateCondition(ConditionSet* conditions, i16 mild, i16 severe);
i16 EaseCondition(ConditionSet* conditions, i16 mild, i16 severe);
const char* NextConditionName(ConditionSet* conditions, i16* cursor);
i16 GetFirstConditionIndex(CharacterCore* character);

#endif
