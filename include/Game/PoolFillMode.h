#ifndef GITEN_GAME_POOLFILLMODE_H
#define GITEN_GAME_POOLFILLMODE_H

#include <EnumDomain.h>
#include <Ints.h>

typedef enum PoolFillMode {
    POOL_FILL_TO_MAX = 0,
    POOL_FILL_TO_USHORT_MAX = 1,
    POOL_FILL_TO_DOUBLE_MAX = 2,
} PoolFillMode;

#endif
