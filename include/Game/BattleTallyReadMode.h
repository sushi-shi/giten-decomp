#ifndef GITEN_GAME_BATTLETALLYREADMODE_H
#define GITEN_GAME_BATTLETALLYREADMODE_H

#include <EnumDomain.h>
#include <Ints.h>

// Remember an index and read its byte, or roll to expire a selected tally.
// Remembered expiry uses the index from the previous remember/read call.
GZ_ENUM_BEGIN_SPLIT(BattleTallyReadMode, i16)
    BATTLE_TALLY_EXPIRE_REMEMBERED = -1,
    BATTLE_TALLY_EXPIRE_SELECTED = 0,
    BATTLE_TALLY_REMEMBER_AND_READ = 1
GZ_ENUM_END_SPLIT(BattleTallyReadMode)

#endif // GITEN_GAME_BATTLETALLYREADMODE_H
