#ifndef GITEN_GAME_EQUIPREQUIREMENTS_H
#define GITEN_GAME_EQUIPREQUIREMENTS_H

#include <Game/Character.h>
#include <Game/ItemRecord.h>

#define ITEM_REQUIREMENT_NO_STAT_BONUS 0

// Keep the comparisons in the caller: their short-circuit exits differ.
#define LacksItemRequiredStats(member, record, statBonus)                                          \
    (GetStatTotal((member), STAT_VITALITY) + (statBonus) < GetItemRequiredVitality(record)         \
     || GetStatTotal((member), STAT_DEXTERITY) + (statBonus) < GetItemRequiredDexterity(record))

#endif // GITEN_GAME_EQUIPREQUIREMENTS_H
