#ifndef GITEN_GAME_TARGETAREA_H
#define GITEN_GAME_TARGETAREA_H

#include <EnumDomain.h>
#include <Ints.h>

// clang-format off
typedef enum TargetArea {
    TARGET_AREA_SELECTED_ONLY = 0,
    TARGET_AREA_LINE = 2,
    TARGET_AREA_VISIBLE_FIRST = 6,
    TARGET_AREA_VISIBLE_LAST = 7,
    TARGET_AREA_WEAPON_HITS = 0xff
} TargetArea;
// clang-format on

#endif
