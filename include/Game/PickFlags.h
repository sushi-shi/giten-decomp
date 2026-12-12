#ifndef GITEN_GAME_PICKFLAGS_H
#define GITEN_GAME_PICKFLAGS_H

#include <Ints.h>

typedef struct PickFlags {
    i8 recordFlagA : 1;
    u8 recordFlagB : 1;
    u8 itemSkill : 1;
} PickFlags;

#endif
