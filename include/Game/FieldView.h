#ifndef GITEN_GAME_FIELDVIEW_H
#define GITEN_GAME_FIELDVIEW_H

#include <rva.h>

#include <EnumDomain.h>
#include <Enums.h>
#include <Game/GameState.h>
#include <Game/MoveCommand.h>
#include <Game/ViewDirection.h>
#include <Game/WallKind.h>

extern i16 g_viewCells[4][7];

void GetMapSize(i16* width, i16* height);

i32 GetViewDirection(void);

void ClearDrawTable(void);
void MarkDrawCell(i16 index);

b16 GetPartyView(i16 x, i16 y);
i16 DistanceFromParty(i16 x, i16 y);

i16 StepViewCell(i16 col, i16 row, i32 dir, i16 axis);
b32 CanFloodViewCell(i16 col, i16 row, i32 direction);
void ViewCellToMapCell(i16 x, i16 y, i32 dir, i16* col, i16* row, i16 width, i16 height);

i32 GetWallAt(i16 x, i16 y, i32 side, i16 width, i16 height);

i32 ViewCellHasWall(i16 x, i16 y, i32 dir, i16 col, i16 row, i32 side, i16 width, i16 height);

void FloodViewCells(
    i16 x,
    i16 y,
    i32 dir,
    i16 col,
    i16 row,
    i16 previousStep,
    i16 blockedStep,
    i16 width,
    i16 height
);

#ifdef __cplusplus
void UpdateViewCells(i32 x, i32 y);
#else
void UpdateViewCells(i16 x, i16 y);
#endif

#ifdef __cplusplus
b16 IsCellInViewCone(i32 x, i32 y, i32 cellX, i32 cellY);
#else
b16 IsCellInViewCone(i16 x, i16 y, i16 cellX, i16 cellY);
#endif
MapCoord GetLayerOrigin(i16 layer);
MapCoord GetWorldBlockOffset(i16 x, i16 y);
i16 GetWorldMapBlock(i16 x, i16 y);
i16 GetWorldBlockX(i16 x);
i16 GetWorldBlockY(i16 y);
MapCoord GetWorldCellAt(i16 x, i16 y);
MapCoord GetMouseWorldCell(void);
b16 IsWorldCellInMap(i16 x, i16 y);
#define OppositeDirection(direction) (((direction) - 2) & 3)

i16 TurnDirection(i16 direction, i16 turn);
static __inline void ApplyFacingOffset(i16* x, i16* y, i16 direction, i16 across, i16 along) {
    switch (direction & 3) {
        case VIEW_NORTH:
            *x += across;
            *y += along;
            break;
        case VIEW_EAST:
            *x -= along;
            *y += across;
            break;
        case VIEW_SOUTH:
            *x -= across;
            *y -= along;
            break;
        case VIEW_WEST:
            *x += along;
            *y -= across;
            break;
    }
}

MapCoord MoveMapCoord(MapCoord pos, i16 direction, i16 across, i16 along);
MapCoord OffsetCoordClamped(MapCoord pos, i16 direction, i16 across, i16 along);
void OffsetMapCoord(i16* x, i16* y, i16 dir, i16 across, i16 along);
i16 GetWallAtOffset(i16 x, i16 y, i16 dir, i16 across, i16 along);
void StepMapCoordBy(i16* x, i16* y, i16 direction, i16 across, i16 along);
i16 GetWallAtOffsetClamped(i16 x, i16 y, i16 dir, i16 across, i16 along);
i16 GetCellWall(i16 direction, i16 turn, u16 cell);
u16 GetRotatedWallAtOffset(i16 x, i16 y, i16 dir, i16 across, i16 along);
i16 GetMapWallKind(i16 x, i16 y, i16 direction);
i16 StepMapCoord(i16* x, i16* y, i16 dir, i16 turn);
typedef enum WallStopMode {
    WALL_STOP_GEOMETRY = 0,
    WALL_STOP_MOVEMENT = 1
} WallStopMode;

enum {
    WALL_STOP_SOLID = 3
};

u8 WallStops(i16 wall, i16 mode);
i16 GetCellWallStop(i16 direction, i16 turn, u16 cell);
i16 GetWallStopCode(u16 cell, i16 mode);
i16 GetFacingBit(void);
MapCoord RelativeOffset(i16 x0, i16 y0, i16 direction, i16 x1, i16 y1);
void OffsetMapCoordFacing(i16* x, i16* y, i16 direction, i16 across, i16 along);
i16 WallStopsToward(i16 x, i16 y, i16 direction, i16 turn);

void RebuildViewScene(void);

#endif
