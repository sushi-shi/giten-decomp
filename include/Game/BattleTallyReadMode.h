#ifndef GITEN_GAME_BATTLETALLYREADMODE_H
#define GITEN_GAME_BATTLETALLYREADMODE_H

#include <EnumDomain.h>
#include <Ints.h>

typedef enum BattleTallyReadMode {
    BATTLE_TALLY_EXPIRE_REMEMBERED = -1,
    BATTLE_TALLY_EXPIRE_SELECTED = 0,
    BATTLE_TALLY_REMEMBER_AND_READ = 1
} BattleTallyReadMode;

#endif
