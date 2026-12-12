#ifndef GITEN_GAME_AREAMAP_H
#define GITEN_GAME_AREAMAP_H

#include <rva.h>

#include <EnumDomain.h>
#include <Enums.h>
#include <Game/CellCode.h>
#include <Game/ViewDirection.h>
#include <Ints.h>

typedef struct CellHead {
    u8 x;
    u8 y;
    u8 code;
} CellHead;

#define CELL_LIST_X_END 0xff
#define IsCellListEnd(cell) ((cell)->x == CELL_LIST_X_END)

typedef enum CellEventKind {
    CELL_EVENT_NONE = 0,
    CELL_EVENT_WARP = 1,
    CELL_EVENT_BATTLE = 2,
    CELL_EVENT_SCRIPT = 3,
    CELL_EVENT_OBJECT = 4,
    CELL_EVENT_WORLD_EXIT = 5,
    CELL_EVENT_FROZEN_SCENE = 6,
    CELL_EVENT_CHUTE = 7,
    CELL_EVENT_STAIRS = 8,
    CELL_EVENT_FORCED_MOVE = 9,
    CELL_EVENT_FLOOR_PROPERTY = 10,
    CELL_EVENT_TRAP = 11,
    CELL_EVENT_FADE_SCENE = 12,
    CELL_EVENT_INERT = 13,
    CELL_EVENT_MARKED_WARP = 14
} CellEventKind;

typedef enum CellKindFlags {
    CELL_KIND_CHECK_FACING = 1
} CellKindFlags;

typedef enum CellTrapAlignmentMask {
    CELL_TRAP_AFFECTS_LAW = 1,
    CELL_TRAP_AFFECTS_NEUTRAL = 2,
    CELL_TRAP_AFFECTS_CHAOS = 4,
    CELL_TRAP_AFFECTS_ALL = 7
} CellTrapAlignmentMask;

typedef struct CellKind {
    u8 code;
    u8 kind;
    u8 flags;
    u8 pad03;
} CellKind;

typedef struct WarpCell {
    CellHead head;
    u8 dest[3];
    u8 disableFlag[2];
    u8 destArea;
} WarpCell;

typedef struct BattleCell {
    CellHead head;
    u8 disableFlag[2];
    u8 dest[2];
    u8 battleFlag[2];
    u8 pad09[2];
} BattleCell;

typedef struct LinkCell {
    CellHead head;
    u8 disableFlag[2];
    u8 facings;
    i16 spotX;
    u8 spotY;
    u8 pad09[3];
    u16 script;
} LinkCell;

typedef struct ObjectCell {
    CellHead head;
    u8 disableFlag[2];
    u8 dest[3];
} ObjectCell;

typedef struct ExitCell {
    CellHead head;
    u8 dest[3];
    u8 disableFlag[2];
    union {
        u8 damagePercent;
        u8 alignmentMask;
    } trap;
    u8 secondaryDamagePercent;
} ExitCell;

typedef struct TreasureBox {
    CellHead head;
    u8 pad03[2];
    u8 dest[3];
    u8 pad08[3];
    u8 flagBank;
    u8 flagIndex;
    u8 pad0d[3];
} TreasureBox;

typedef struct ScriptCell {
    CellHead head;
    u8 disableFlag[2];
    u8 dest[3];
    u8 pad08[7];
    u16 script;
} ScriptCell;

typedef struct LevelMusic {
    u8 flagBank;
    u8 flagIndex;
    u8 music;
} LevelMusic;

typedef struct LevelMusicSet {
    LevelMusic choices[5];
} LevelMusicSet;

typedef struct DoorCell {
    CellHead head;
    u8 disableFlag[2];
    u8 pad05[11];
} DoorCell;

typedef struct MapSpawn {
    u8 xLayer;
    u8 y;
    u8 flagBank;
    u8 flagIndex;
} MapSpawn;

#define GetMapSpawnX(spawn) ((spawn)->xLayer & 0x7f)

#define GetMapSpawnLayer(spawn) ((spawn)->xLayer >> 7)

u16* GetWallMap(void);

typedef struct AreaLevel {
    u8* blockBits;
    u16* walls;
    WarpCell* warps;
    BattleCell* battles;
    LinkCell* links;
    ObjectCell* objects;
    MapSpawn* spawns;
    ScriptCell* scripts;
    DoorCell* doors;
    ExitCell* exits;
    TreasureBox* boxes;
    u8* roomDoors;
    u8* roomWalls;
    i16 width;
    i16 height;
    u8 revealFlagBank;
    u8 revealFlagIndex;
    i16 floor;
    u8 wallSet;
    u8 wallVariant;
    u8 byte3e;
    u8 byte3f;
    LevelMusicSet music;
    u8 defaultMusic;
    u8* roomBits;
} AreaLevel;

typedef struct AreaMap {
    i16 area;
    char* name;
    i16 levelCount;
    AreaLevel* levels[];
} AreaMap;

static __inline AreaLevel* AreaLevelAt(AreaMap* map, i16 level) {
    return map->levels[level];
}

typedef struct AreaLevelRecord {
    u16 blockBitsOffset;
    u16 wallsOffset;
    u16 warpsOffset;
    u16 battlesOffset;
    u16 linksOffset;
    u16 objectsOffset;
    u16 spawnsOffset;
    u16 scriptsOffset;
    u16 doorsOffset;
    u16 exitsOffset;
    u16 boxesOffset;
    u16 roomDoorsOffset;
    u16 roomWallsOffset;
    i16 width;
    i16 height;
    u8 revealFlagBank;
    u8 revealFlagIndex;
    i16 floor;
    u8 wallSet;
    u8 wallVariant;
    u8 byte24;
    u8 byte25;
    LevelMusicSet music;
    u8 defaultMusic;
    u16 roomBitsOffset;
} AreaLevelRecord;

typedef struct AreaRecord {
    i16 area;
    u16 nameOffset;
    i16 levelCount;
    u16 levelOffsets[1];
} AreaRecord;

static __inline u16 GetAreaLevelOffset(const AreaRecord* record, i32 level) {
    return record->levelOffsets[level];
}

extern AreaMap* g_areaMap;
extern AreaLevel* g_areaLevel;

extern i16 g_cellX;
extern i16 g_cellY;
extern u8 g_cellCode;
extern u8 g_cellDestDirection;
extern i16 g_cellDestX;
extern i16 g_cellDestY;
extern i16 g_cellDestLevel;
extern i16 g_cellDestArea;

b16 IsCellAt(i16 x, i16 y, const CellHead* cell);
b16 IsCellFlagSet(const void* record, i16 offset);
const CellKind* FindCellKind(const CellHead* cell);

#define CELL_FIELD_NONE (-1)

void LatchCellDestination(const CellHead* cell, i16 x, i16 y, i16 direction, i16 level, i16 area);

b16 IsReservedObjectCell(const CellHead* cell);

void DecodeAreaMap(AreaMap* map, u8* record);

char* GetAreaName(void);
i16 GetLevelFloor(void);

b16 IsDarkCell(i16 x, i16 y);
b16 IsCellCommandBlocked(i16 x, i16 y);
b16 IsRoomCell(i16 x, i16 y);
typedef enum CellScanMode {
    CELL_SCAN_DRAW_ICONS = 0,
    CELL_SCAN_TEST = 1
} CellScanMode;

i16 IsCellBlocked(i16 level, i16 mode, i16 x, i16 y);
i16 CheckBlockingCell(const CellHead* cell, i16 mode, i16 flagOffset, i16 x, i16 y);
i16 GetEventCellCode(i16 x, i16 y);
i16 IsStepBarred(i16 x, i16 y, i16 direction, i16 turn);
i16 WrapMapCoord(i16 value, i16 size);
i16 ClampMapCoord(i16 value, i16 size);
i16 RevealAreaMapAt(i16 x, i16 y);
void WrapMapPosition(i16* x, i16* y);
void ClampMapPosition(i16* x, i16* y);
i16 GetWarpCodeAtOffset(i16 dx, i16 dy);
i16 GetCellAtOffset(i16 dx, i16 dy);
typedef enum LevelListKind {
    LEVEL_LIST_ROOMS = 0,
    LEVEL_LIST_DOORS = 1
} LevelListKind;
u8* GetLevelList(i16 which);
b16 IsLevelMapRevealed(void);
ExitCell* CopyExitAt(i16 x, i16 y, ExitCell* out);

TreasureBox* GetMapTreasureBoxes(void);
TreasureBox* FindTreasureBoxAt(i16 x, i16 y, i16 select);

#endif
