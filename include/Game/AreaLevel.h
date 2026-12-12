#ifndef GITEN_GAME_AREALEVEL_H
#define GITEN_GAME_AREALEVEL_H

#include <rva.h>

#include <EnumDomain.h>
#include <Enums.h>
#include <Game/MapArea.h>
#include <Gfx/TextureLoad.h>
#include <Ints.h>

struct MapSpawn;

enum {
    FLAG_PRESERVATION_KEEP = -1
};

#ifdef __cplusplus
extern "C" {
#endif

    void SetAreaFlagPreservation(i16 preserveAreaFlags, i16 preserveLevelFlags);
    void SelectAreaLevel(i16 level, i16 force);

    void SpawnMapObjects(i16 cellCode);
    i16 IsSpawnEnabled(struct MapSpawn* entry);

    i16 GetCellSpawnRate(i16 code);

    void SetSpawnInterval(i16 interval);

    void MarkRoomRegions(u8* walls, u8* doors, i16 width, i16 height);

    i16 RoomRegionsChanged(u8* walls, u8* doors, i16 width, i16 height);

    void ResetFieldMemory(void);

#ifdef __cplusplus
}
#endif

#endif
