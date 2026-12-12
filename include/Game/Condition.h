#ifndef GITEN_GAME_CONDITION_H
#define GITEN_GAME_CONDITION_H

#include <rva.h>

#include <EnumDomain.h>
#include <Enums.h>
#include <Game/ConditionId.h>
#include <Game/InflictCode.h>
#include <Game/RestoreEffect.h>
#include <Ints.h>
#include <Util/BitSet.h>

typedef struct ConditionSet {
    u8 bits[CONDITION_BITMAP_BYTES];
    u8 ages[CONDITION_COUNT];
} ConditionSet;

#define GetConditionBits(conditions) ((conditions)->bits)

static __inline void ClearCondition(ConditionSet* conditions, i16 condition) {
    ClearBit(GetConditionBits(conditions), condition);
}

#define AccumulateConditionBits(conditions, found)                                                 \
    do {                                                                                           \
        i16 conditionByte;                                                                         \
        for (conditionByte = 0; conditionByte < CONDITION_BITMAP_BYTES; conditionByte++) {         \
            (found) |= GetConditionBits(conditions)[conditionByte];                                \
        }                                                                                          \
    } while (0)

extern i16 g_statusCondition;

const char* GetConditionName(i16 bit);
b16 HasCondition(ConditionSet* conditions, i16 condition);
i16 ConditionKindApplies(i16 kind, ConditionSet* conditions);

typedef enum ConditionAddResult {
    CONDITION_ADD_ALREADY_HELD = -1,
    CONDITION_ADD_BLOCKED = 0,
    CONDITION_ADD_ADDED = 1,
    CONDITION_ADD_CANCELLED_OPPOSITE = 2
} ConditionAddResult;

i16 AddCondition(ConditionSet* conditions, i16 condition);
i16 LastConditionIn(ConditionSet* conditions, const i16* list);
void ClearConditionList(ConditionSet* conditions, const i16* list);
i16 GetDisablingCondition(ConditionSet* conditions);
void ClearBattleConditions(ConditionSet* conditions);
void ClearLeaveConditions(ConditionSet* conditions);
void ClearAllConditions(ConditionSet* conditions);

i16 GetFatalCondition(ConditionSet* conditions);

typedef enum ConditionChangeResult {
    CONDITION_CHANGE_NONE = 0,
    CONDITION_CHANGE_MILD = 1,
    CONDITION_CHANGE_SEVERE = 2
} ConditionChangeResult;

i16 EaseSleep(ConditionSet* conditions);
const char* GetFirstConditionName(ConditionSet* conditions);

i16 GetPickBlockingCondition(ConditionSet* conditions);

#endif
