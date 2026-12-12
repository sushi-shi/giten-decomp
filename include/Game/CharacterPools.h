#ifndef GITEN_GAME_CHARACTERPOOLS_H
#define GITEN_GAME_CHARACTERPOOLS_H

#include <EnumDomain.h>
#include <Enums.h>
#include <Util/CurMax.h>

// clang-format off
typedef enum CharacterPoolMask {
    POOL_MASK_NONE = 0,
    POOL_MASK_HP = 1,
    POOL_MASK_MP = 2,
    POOL_MASK_BOTH = POOL_MASK_HP | POOL_MASK_MP
} CharacterPoolMask;
// clang-format on

enum {
    POOL_PERCENT_AMOUNT_BASE = 100,
    POOL_PERCENT_AMOUNT_MIN = 1
};

typedef struct CharacterPools {
    CurMax hp;
    CurMax mp;
} CharacterPools;

#endif
