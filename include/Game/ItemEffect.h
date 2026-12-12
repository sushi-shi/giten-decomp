#ifndef GITEN_GAME_ITEMEFFECT_H
#define GITEN_GAME_ITEMEFFECT_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/AttackAttribute.h>
#include <Game/BattleEffect.h>
#include <Game/Character.h>
#include <Game/Condition.h>
#include <Game/InflictCode.h>
#include <Game/RestoreEffect.h>
#include <Ints.h>

extern i16 g_pendingCondition;

void UseRestoreItem(CharacterCore* user, CharacterCore* target);
void UseAttackItem(CharacterCore* user, CharacterCore* target);
void UseKind5Item(CharacterCore* user, CharacterCore* target);
void UseInertItem(CharacterCore* user, CharacterCore* target);

i16 ComputeRestoreAmount(i16 code, CharacterCore* user, u16 max);

i16 ApplyRestoreEffect(i16 kind, i16 hp, CharacterCore* target, i16 mp);

#define RestoreEffectAllowsCondition(result)                                                       \
    ((result) >= RESTORE_RESULT_EFFECT_REPORTED                                                    \
     && (result) <= (RESTORE_RESULT_NO_EFFECT_REPORTED - 1))

static __inline void ClearEffectConditions(ConditionSet* conditions, const i16* list) {
    g_effectCondition = LastConditionIn(conditions, list);
    ClearConditionList(conditions, list);
}

i16 ResolveInflictedCondition(i16 code, CharacterCore* target);

void InflictCondition(i16 code, CharacterCore* target);

i16 IsConditionResisted(CharacterCore* target, i16 code);
b16 ItemResistsCondition(i16 item, i16 condition);

b16 RollItemHit(CharacterCore* user, CharacterCore* target, b16 sameSide);
i32 ComputeItemDamage(CharacterCore* attacker, CharacterCore* target, b16 hit);
b16 RollItemCondition(
    CharacterCore* attacker,
    CharacterCore* target,
    i16 resistance,
    i16 condition
);

b16 RunItemAttack(CharacterCore* user, CharacterCore* target);

void ApplyItemResistanceMultiplier(i16 item, i16* multipliers);
i16 ScaleResistanceByEquipment(CharacterCore* character, i16 resistance, i16 attribute);

b16 ItemGuardsAttackAttribute(i16 item, i16 attribute);
i16 CountEquippedAttributeGuards(CharacterCore* character, i16 attribute);

typedef struct PoolRegen {
    i16 hp;
    i16 mp;
} PoolRegen;

void AddItemRegen(i16 item, PoolRegen* regen);

PoolRegen ApplyEquipmentRegen(CharacterCore* character);

void RecalcDerivedStats(CharacterCore* character);

b16 IsFieldConditionRestricted(i16 condition);

#endif
