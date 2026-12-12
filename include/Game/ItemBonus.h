#ifndef GITEN_GAME_ITEMBONUS_H
#define GITEN_GAME_ITEMBONUS_H

#include <Game/Character.h>
#include <Game/GemItems.h>
#include <Ints.h>

i16 GemItemId(i16 index);

void AddItemStatBonuses(i16 item, i16* bonuses, i16 indexed);

i16 GetItemMagicDefenseBonus(i16 item);
i16 GetItemMagicAccuracyBonus(i16 item);
i16 GetItemPhysicalEvasionBonus(i16 item);
i16 GetItemMagicPowerBonus(i16 item);

void AddItemStatPoints(i16 item, i16* stats);

#endif
