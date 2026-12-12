#ifndef GITEN_GAME_TARGETCOUNTMODE_H
#define GITEN_GAME_TARGETCOUNTMODE_H

#include <EnumDomain.h>
#include <Ints.h>

// clang-format off
typedef enum TargetCountMode {
    TARGET_COUNT_RANDOM_TARGETS = 0,
    TARGET_COUNT_ALL_TARGETS = 15
} TargetCountMode;
// clang-format on

#define TARGET_COUNT_NIBBLE_MASK 0xf
#define TARGET_COUNT_MODE_SHIFT 4

#endif
