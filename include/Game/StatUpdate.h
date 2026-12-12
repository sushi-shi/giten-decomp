#ifndef GITEN_GAME_STATUPDATE_H
#define GITEN_GAME_STATUPDATE_H

#include <Game/Character.h>

i16 ClearStatModifiers(StatBlock* stats);
void UpdateStatTotals(StatBlock* stats);
void ApplyStatFlags(CharacterCore* character);
i32 CalcMaxHp(CharacterCore* character);
i32 CalcMaxMp(CharacterCore* character);

#endif
