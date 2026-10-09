#ifndef GITEN_GAME_AREALEVEL_H
#define GITEN_GAME_AREALEVEL_H

#include <rva.h>

#include <EnumDomain.h>
#include <Enums.h>
#include <Game/MapArea.h>
#include <Gfx/TextureLoad.h>
#include <Ints.h>

struct MapSpawn;

GZ_ENUM_CONST_BEGIN(FlagPreservationControls)
    FLAG_PRESERVATION_KEEP = -1
GZ_ENUM_CONST_END(FlagPreservationControls)

// The area-level switch (areamap.c) and its callees. Codegen constraint: kept
// apart from <Game/FieldMap.h> (field.c's RunFieldEncounter) and
// <Game/AreaMap.h> (reached by winmain through Platform/GameApi.h).

#ifdef __cplusplus
extern "C" {
#endif

    void SetAreaFlagPreservation(i16 preserveAreaFlags, i16 preserveLevelFlags);
    void SelectAreaLevel(i16 level, i16 force);

    void SpawnMapObjects(i16 cellCode);
    i16 IsSpawnEnabled(struct MapSpawn* entry);

    // The spawn rate word (+7) of a cell code's object table (0 without one).
    // @identity-TODO: label-only.
    i16 GetCellSpawnRate(i16 code);

    // fieldobj's spawn pacing.
    void SetSpawnInterval(i16 interval);

    // @identity-TODO: label-only; named from their bodies.

    void MarkRoomRegions(u8* walls, u8* doors, i16 width, i16 height);

    i16 RoomRegionsChanged(u8* walls, u8* doors, i16 width, i16 height);

    // Clears the 0x100-byte field memory (unless it is kept).
    void ResetFieldMemory(void);

#ifdef __cplusplus
}
#endif

#endif // GITEN_GAME_AREALEVEL_H
