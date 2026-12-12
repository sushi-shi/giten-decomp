#ifndef GITEN_GAME_PARTYSTEP_H
#define GITEN_GAME_PARTYSTEP_H

#include <EnumDomain.h>

typedef enum PartyStepResult {
    STEP_BLOCKED = 0,
    STEP_WALK = 1,
    STEP_DOOR = 0x10
} PartyStepResult;

#endif
