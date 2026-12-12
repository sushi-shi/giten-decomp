#ifndef GITEN_GAME_WORLDMAP_H
#define GITEN_GAME_WORLDMAP_H

#include <rva.h>

#include <EnumDomain.h>
#include <Enums.h>
#include <Game/FieldObject.h>
#include <Game/FieldView.h>
#include <Game/ViewDirection.h>
#include <Gfx/WorldMap.h>
#include <Ints.h>

typedef enum WorldMapRequest {
    WORLD_MAP_REQUEST_EXIT = -1,
    WORLD_MAP_REQUEST_NONE = 0,
    WORLD_MAP_REQUEST_SAVED_SPOT = 1
} WorldMapRequest;

extern i16 g_worldMapRequest;

char* FormatWorldMapLocation(void);

extern i16 g_worldMapX;
extern i16 g_worldMapY;

extern i16 g_infoPlane;

#include <Game/GameState.h>

#define WORLD_BLOCK_WIDTH 288
#define WORLD_BLOCK_HEIGHT 200
#define WORLD_BLOCK_COLUMNS 8
#define WORLD_BLOCK_ROWS 11

#define WORLD_ENCOUNTER_GROUPS 6
#define WORLD_ENCOUNTER_CELL_WIDTH 32
#define WORLD_ENCOUNTER_CELL_HEIGHT 40
#define WORLD_ENCOUNTER_COLUMNS (WORLD_BLOCK_WIDTH / WORLD_ENCOUNTER_CELL_WIDTH)
#define WORLD_ENCOUNTER_CELLS                                                                      \
    (WORLD_ENCOUNTER_COLUMNS * (WORLD_BLOCK_HEIGHT / WORLD_ENCOUNTER_CELL_HEIGHT))

typedef struct WorldEncounterChoices {
    i16 groups[WORLD_ENCOUNTER_GROUPS];
} WorldEncounterChoices;

typedef struct WorldEncounterWeights {
    u8 weights[WORLD_ENCOUNTER_GROUPS];
} WorldEncounterWeights;

typedef struct WorldEncounterVariant {
    u16 condition;
    u8 chance;
    u8 maximum;
    u8 weights;
    u8 choices;
} WorldEncounterVariant;

typedef struct WorldEncounterCell {
    u8 fieldTable;
    WorldEncounterVariant variants[2];
} WorldEncounterCell;

static __inline WorldEncounterVariant*
GetWorldEncounterVariant(WorldEncounterCell* cell, i16 index) {
    return &cell->variants[index];
}

typedef struct EncounterFieldImage {
    u8 image;
    u8 variant;
    u8 option;
} EncounterFieldImage;

void FreeEncounterTables(void);
void LoadEncounterTables(void);
void LoadFieldTable(void);
void PrepareFieldRandom(void);
i16 LoadWorldEncounterBlock(i16 x, i16 y);
i16 PickWorldEncounterGroup(i16 weights, i16 choices);
i16 CheckWorldEncounterInterval(void);
b16 TestWorldEncounterChance(i16 chance);
i16 PrepareWorldEncounter(i16 weights, i16 choices, i16 maximum);
i16 GetWorldEncounterMaximum(i16 maximum);
i16 GetPartyEncounterSizeBonus(void);
i16 AssignWorldEncounterGroups(i16 count);
extern u8 g_worldEncounterGroupSlots[FIELD_OBJECT_COUNT];

i16 RollWorldMapEncounter(i16 x, i16 y);

b16 PickWorldMapDestination(i16 layer);
i16 GetWorldTravelDirection(i16 x, i16 y);
i16 GetWorldTravelLateralDelta(i16 x, i16 y, i16 direction);

i16 StepWorldMapTravel(i16 layer, i16 speed);
MapCoord ComputeWorldTravelStep(i16 layer, i16 x, i16 y, i16 destX, i16 destY, i16 speed);
MapCoord FindWorldTravelStep(i16 layer, i16 x, i16 y, i16 destX, i16 destY);
void LoadWorldTravelCandidates(i16 layer, i16 x, i16 y, i16 direction);
void MarkReachableWorldTravelCells(i16 row, i16 column);
void WeightWorldTravelCandidates(i16 lateral);
static __inline void GetWorldTravelGridOffset(i16 x, i16 y, i16 direction, i16* row, i16* column) {
    switch (direction) {
        case VIEW_NORTH:
            *row = -y;
            *column = x;
            break;
        case VIEW_EAST:
            *row = x;
            *column = y;
            break;
        case VIEW_SOUTH:
            *row = y;
            *column = -x;
            break;
        case VIEW_WEST:
            *row = -x;
            *column = -y;
            break;
    }
}

void PreferWorldTravelDestination(i16 x, i16 y, i16 direction);
extern const u8 g_worldTravelTerrainFlags[16];

extern MapCoord g_worldTravelHistory[];
MapCoord GetBestWorldTravelStep(i16 direction);
void ExcludeWorldTravelStep(i16 x, i16 y, i16 direction);

void GrowRoute(i16 more);
void FreeRoute(void);
void PushRoutePoint(MapCoord point);
MapCoord PopRoutePoint(void);
i16 IsRouteActive(void);

typedef struct WorldMapPlaceGrid {
    u8 places[5][9];
} WorldMapPlaceGrid;

typedef struct WorldMapPlaceOffsets {
    u16 count;
    u16 offsets[1];
} WorldMapPlaceOffsets;

char* FormatWorldMapPlaceAt(i16 x, i16 y);
char* FormatWorldMapPlace(i16 place);
void DrawWorldMapPlaceName(i16 place);

void LoadWorldMapPlaces(void);

void FreeWorldMapPlaces(void);

void ShowWorldMapPlaceName(i16 x, i16 y, i16 force);

typedef struct WorldMapBlock {
    u32 reserved;
    i16 index;
} WorldMapBlock;

extern i16 g_worldMapOverlayFlags[89];

void LoadWorldMapBlockImage(i16 block, i16 slot);
void ClearWorldMapBlock(i16 slot);
void SwapWorldMapBlocks(i16 first, i16 second);
void DrawWorldMapBlock(i16 slot, i16 x, i16 y);
void RotateWorldMapBlocks(i16 x, i16 y);
void LoadWorldMapBlocks(i16 block);

void ResetWorldMapBlocks(i16 freeOverlay);

void ScrollWorldMapView(i16 x, i16 y);

static __inline void ClampWorldMapViewOrigin(MapCoord* origin) {
    if (origin->x < 0) {
        origin->x = 0;
    }
    if (origin->x > 1664) {
        origin->x = 1664;
    }
    if (origin->y < 0) {
        origin->y = 0;
    }
    if (origin->y > 1872) {
        origin->y = 1872;
    }
    origin->x &= ~7;
    origin->y &= ~7;
}

MapCoord GetWorldMapViewOrigin(i16 x, i16 y);
MapCoord GetCenteredWorldMapViewOrigin(i16 x, i16 y);
MapCoord GetWorldViewBlockDelta(i16 x, i16 y);
u8 GetWorldMapCellCode(i16 layer, i16 x, i16 y);

void FreeWorldMapScreenSave(void);
void RestoreWorldMapCursor(void);

void DiscardWorldMapScreenSave(void);

void RestoreWorldMapScreenSave(void);

i16 TickStepCounter(void);

typedef struct WorldMapEvent {
    i16 x;
    i16 y;
    u8 pad04;
    u8 flagBank;
    u8 flagIndex;
    u8 script;
    u8 entry;
    u8 params[7];
} WorldMapEvent;

typedef struct WorldMapEventTable {
    u16 count;
    u16 offsets[1];
} WorldMapEventTable;

void FreeWorldMapEvents(void);
void LoadWorldMapEvents(void);

void MarkWorldMapEventSpot(i16 x, i16 y);

b16 PrepareNearbyWorldMapEvent(i16 x, i16 y);

typedef enum WorldMapPhase {
    WORLD_MAP_PHASE_LOAD = 0,
    WORLD_MAP_PHASE_SAVE_VIDEO = 1,
    WORLD_MAP_PHASE_ENTER = 2,
    WORLD_MAP_PHASE_LOAD_BLOCKS = 3,
    WORLD_MAP_PHASE_SCROLL_VIEW = 4,
    WORLD_MAP_PHASE_WAIT_DESTINATION = 5,
    WORLD_MAP_PHASE_TRAVEL = 6,
    WORLD_MAP_PHASE_FADE_OUT = 7,
    WORLD_MAP_PHASE_CLOSE = 8,
    WORLD_MAP_PHASE_LEAVE_FOR_STATE = 9,
    WORLD_MAP_PHASE_REENTER = 10
} WorldMapPhase;

b16 RunWorldMap(void);

void SetWorldMapSpot(i16 layer, i16 x, i16 y);

#endif
