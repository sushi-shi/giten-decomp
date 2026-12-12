#ifndef GITEN_GAME_ATTACK_H
#define GITEN_GAME_ATTACK_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/AttackAttribute.h>
#include <Game/Character.h>
#include <Game/Clock.h>
#include <Game/Condition.h>
#include <Ints.h>

extern i16 g_attackResistance;
extern i16 g_attackAttribute;
extern i16 g_attackCondition;

enum {
    EXCEPTIONAL_ATTACK_MOON_SHIFT = 13,
    EXCEPTIONAL_ATTACK_MOON_PERIOD = 14,
    EXCEPTIONAL_ATTACK_MOON_FIRST = 1
};

static __inline i32 GetExceptionalAttackMoonWeight(u8 moonPhase) {
    return (moonPhase + EXCEPTIONAL_ATTACK_MOON_SHIFT) % EXCEPTIONAL_ATTACK_MOON_PERIOD
           + EXCEPTIONAL_ATTACK_MOON_FIRST;
}

static __inline double GetExceptionalAttackLuckScore(CharacterCore* actor) {
    double value = GetStatTotal(actor, STAT_INTUITION);
    value *= 0.5;
    value += GetStatTotal(actor, STAT_FORTUNE);
    return value;
}

static __inline i32 GetExceptionalAttackStatSum(CharacterCore* actor) {
    return GetStatTotal(actor, STAT_PROTECTION) + GetStatTotal(actor, STAT_INTUITION);
}

#define ApplyAttackAccuracyConditions(character, accuracy)                                         \
    do {                                                                                           \
        if (HasCondition(GetCharacterConditions(character), CONDITION_BLIND)) {                    \
            (accuracy) /= 4;                                                                       \
            if ((accuracy) < 1) {                                                                  \
                (accuracy) = 1;                                                                    \
            }                                                                                      \
        }                                                                                          \
    } while (0)

#define ApplyWeaponPowerConditions(character, power)                                               \
    do {                                                                                           \
        if (HasCondition(GetCharacterConditions(character), CONDITION_DANCE)) {                    \
            (power) *= 2;                                                                          \
        }                                                                                          \
        if (HasCondition(GetCharacterConditions(character), CONDITION_BERSERK)) {                  \
            (power) *= 2;                                                                          \
        }                                                                                          \
    } while (0)

#define FinalizeAttackDamage(damage, attacker)                                                     \
    do {                                                                                           \
        (damage) = ScaleActionValue((damage), g_attackResistance, 2);                              \
        (damage) = ScaleByMoonValue((damage), (attacker)->moonRow, 2);                             \
        (damage) = RandomPercent((damage), -20, 20);                                               \
        (damage) = ClampInt((damage) / 100, 0, 0x7fffffff);                                        \
    } while (0)

#define ATTACK_DAMAGE_FROM_BEHIND_FACTOR 1.5
#define ATTACK_DAMAGE_NONFRONTAL_FACTOR 1.2

#define ApplyFacingDamageBonus(amount, facing)                                                     \
    do {                                                                                           \
        if ((facing) == FACING_FROM_BEHIND) {                                                      \
            (amount) *= ATTACK_DAMAGE_FROM_BEHIND_FACTOR;                                          \
        } else if ((facing) != FACING_FACE_TO_FACE) {                                              \
            (amount) *= ATTACK_DAMAGE_NONFRONTAL_FACTOR;                                           \
        }                                                                                          \
    } while (0)

b16 RollWeaponCondition(
    CharacterCore* attacker,
    CharacterCore* target,
    i16 resistance,
    i16 condition,
    i16 mode
);
i32 ComputeWeaponDamage(CharacterCore* attacker, CharacterCore* target, i16 result);
b16 RollWeaponHit(CharacterCore* attacker, CharacterCore* target, i16 resistance);
i16 RollExceptionalWeaponAttack(
    CharacterCore* attacker,
    CharacterCore* target,
    i16 mode,
    i16 resistance
);

i16 GetEquipmentHitModifier(CharacterCore* attacker, CharacterCore* target);
enum {
    FACING_FACE_TO_FACE = 0,
    FACING_FROM_BEHIND = 2
};

i16 GetCombatantFacingDifference(i16 first, i16 second);
i16 GetCombatantDistance(i16 first, i16 second);
i16 GetCombatantAttackRange(i16 id);
i16 GetAttackRangeExcess(i16 first, i16 second);
i16 RollExceptionalAttack(CharacterCore* attacker, CharacterCore* target, i16 mode, i16 resistance);
b16 RollGunHit(CharacterCore* attacker, CharacterCore* target, i16 resistance);
i16 GetGunAttackPower(const CharacterCore* attacker);
i32 ComputeGunDamage(CharacterCore* attacker, CharacterCore* target, i16 result);
b16 RollGunCondition(CharacterCore* attacker, CharacterCore* target, i16 resistance, i16 condition);

b16 ResolveWeaponAttack(CharacterCore* attacker, CharacterCore* target, i16 mode);

b16 ResolveGunAttack(CharacterCore* attacker, CharacterCore* target, i16 mode);

b16 RollSkillHit(CharacterCore* attacker, CharacterCore* target, b16 sameSide);
i32 ComputeSkillDamage(CharacterCore* attacker, CharacterCore* target, b16 hit);
b16 RollSkillCondition(
    CharacterCore* attacker,
    CharacterCore* target,
    i16 resistance,
    i16 condition
);

typedef enum ResistanceFollowup {
    RESISTANCE_FOLLOWUP_REFLECT = -1,
    RESISTANCE_FOLLOWUP_SUPPRESS = 0,
    RESISTANCE_FOLLOWUP_TARGET = 1
} ResistanceFollowup;

i16 ApplySkillResistanceOutcome(CharacterCore* attacker, i32 amount);
b16 ResolveSkillAttack(CharacterCore* attacker, CharacterCore* target);

void SpendGunRounds(CharacterCore* attacker);

i16 PrepareGunRoundDistribution(const CharacterCore* attacker, i16 count);
i16 GetGunBurstRounds(const CharacterCore* attacker);
i16 PrepareGunBurst(const CharacterCore* attacker, i16 count);
i16 GetGunRequirementPenalty(i16 stat, i16 requirement);
i16 DistributeGunRounds(i16 rounds, i16 count);
i16 ComputeGunBurstPower(i16 rounds);

void SpendAllGunRounds(CharacterCore* attacker);

void LoadGunDistributionTable(void);

#endif
