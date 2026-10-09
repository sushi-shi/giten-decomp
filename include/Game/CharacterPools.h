#ifndef GITEN_GAME_CHARACTERPOOLS_H
#define GITEN_GAME_CHARACTERPOOLS_H

#include <EnumDomain.h>
#include <Enums.h>
#include <Util/CurMax.h>

// clang-format off
GZ_ENUM_FLAGS_BEGIN(CharacterPoolMask, u8)
    POOL_MASK_NONE = 0,
    POOL_MASK_HP = 1,
    POOL_MASK_MP = 2,
    POOL_MASK_BOTH = POOL_MASK_HP | POOL_MASK_MP
GZ_ENUM_END(CharacterPoolMask);
// clang-format on

GZ_ENUM_CONST_BEGIN(PoolPercentAmountScale)
    POOL_PERCENT_AMOUNT_BASE = 100,
    POOL_PERCENT_AMOUNT_MIN = 1
GZ_ENUM_CONST_END(PoolPercentAmountScale)

typedef struct CharacterPools {
    CurMax hp;
    CurMax mp;
} CharacterPools;

#endif // GITEN_GAME_CHARACTERPOOLS_H
