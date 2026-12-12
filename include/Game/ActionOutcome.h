#ifndef GITEN_GAME_ACTIONOUTCOME_H
#define GITEN_GAME_ACTIONOUTCOME_H

#include <EnumDomain.h>

typedef enum ActionOutcome {
    ACTION_OUTCOME_DEFAULT = 0,
    ACTION_OUTCOME_CONDITION = 1,
    ACTION_OUTCOME_BATTLE_TALLY = 2
} ActionOutcome;

#endif
