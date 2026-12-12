#ifndef GITEN_GAME_FIELDACTOR_H
#define GITEN_GAME_FIELDACTOR_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/CharacterCore.h>
#include <Game/FieldLayerIndex.h>
#include <Game/MapCoord.h>
#include <Game/ViewDirection.h>

typedef struct FieldActor {
    CharacterCore core;
    MapCoord pos;
    i16 direction;
    u8 pad219;
    u8 byte21a;
    u8 byte21b;
    u8 pad21c;
    i16 word21d;
    i16 word21f;
    i16 word221;
    i16 hidden;
} FieldActor;

static __inline CharacterCore* GetFieldActorCore(FieldActor* character) {
    return character ? &character->core : NULL;
}

void LoadEnemyGroupSlot(i16 slot, i16 id);

i16 TickEnemySpawnTimer(void);

#endif
