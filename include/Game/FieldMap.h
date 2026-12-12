#ifndef GITEN_GAME_FIELDMAP_H
#define GITEN_GAME_FIELDMAP_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/AreaMap.h>
#include <Game/ViewDirection.h>

void NotifyEncounterStart(void);

void NotifyEncounterEnd(void);

i16 HasTurnElapsed(void);

void RespawnAreaActors(void);

void SetCellMark(i16 area, i16 level, i16 x, i16 y, i16 direction);

void SaveFieldPosition(void);

typedef enum CellMarkMatch {
    CELL_MARK_OFF_CELL = -1,
    CELL_MARK_MATCH = 0,
    CELL_MARK_FACING_DIFFERS = 1
} CellMarkMatch;

i16 IsOnCellMark(i16 checkDirection);

i16 GetCurrentRoomCode(void);
i16 SetCurrentRoomCode(i16 code);

void ResetFieldScene(void);

void UpdateCurrentRoom(void);

void UnloadAreaMap(void);

i16 BuildRoomMap(i16 detectChanges);

void SpawnLevelObjects(void);

void LoadAreaMap(i16 area, i16 level);

void PlayLevelMusic(void);

i16 CheckCellEvent(i16 x, i16 y, i16 level);

#endif
