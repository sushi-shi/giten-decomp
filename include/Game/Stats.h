#ifndef GITEN_GAME_STATS_H
#define GITEN_GAME_STATS_H

#include <rva.h>

#include <Game/Character.h>
#include <Game/PoolFillMode.h>
#include <Ints.h>
#include <Util/CurMax.h>

GZ_ENUM_CONST_BEGIN(CharacterLevelLimit)
    CHARACTER_LEVEL_MAX = 99
GZ_ENUM_CONST_END(CharacterLevelLimit)

GZ_ENUM_CONST_BEGIN(CharacterStatBounds)
    CHARACTER_STAT_MIN = 1,
    CHARACTER_STAT_MAX = 100
GZ_ENUM_CONST_END(CharacterStatBounds)

GZ_ENUM_CONST_BEGIN(BattleStatBounds)
    BATTLE_STAT_MIN = 1,
    BATTLE_STAT_MAX = 999
GZ_ENUM_CONST_END(BattleStatBounds)

GZ_ENUM_CONST_BEGIN(BattleStatScale)
    BATTLE_STAT_SCALE_PERCENT_BASE = 100,
    BATTLE_STAT_SCALE_HALF = 50,
    BATTLE_STAT_SCALE_BOOST = 150
GZ_ENUM_CONST_END(BattleStatScale)

i32 CapCharacterLevel(i16 level);
i32 ClampBattleStatValue(i16 value);
i32 ClampCharacterStatValue(i16 value);
i32 ClampCharacterStatSum(i16 a, i16 b, i16 c);
i32 ScaleBattleStatPercent(i16 value, i16 percent);

void DrainPool(CurMax* pool, i32 amount);

i16 FillPool(CurMax* pool, i32 amount, GZ_ENUM_PARAM(PoolFillMode, i16) mode);
i16 EmptyPoolMask(CharacterPools* pools);

void RecalcDerivedStats(CharacterCore* character);
i16 SumArmorDefenseBonus(CharacterCore* character);

i16 RecalcStatTotals(StatBlock* stats);

b16 ApplyItemStatBonuses(StatBlock* stats, ItemSlot* slots);

static __inline void RecalcEquippedStatTotals(StatBlock* stats, ItemSlot* slots) {
    ApplyItemStatBonuses(stats, slots);
    RecalcStatTotals(stats);
}

#endif // GITEN_GAME_STATS_H
