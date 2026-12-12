#ifndef GITEN_GAME_AUTOMAP_H
#define GITEN_GAME_AUTOMAP_H

#include <rva.h>

#include <EnumDomain.h>
#include <Enums.h>
#include <Game/AutomapMark.h>
#include <Game/GameState.h>
#include <Game/ViewDirection.h>

#define AUTOMAP_VIEW_WIDTH 38
#define AUTOMAP_VIEW_HEIGHT 18
#define MAP_OVERLAY_SIZE 7
#define MAP_OVERLAY_X 1
#define MAP_OVERLAY_Y 14

typedef enum AutomapPhase {
    AUTOMAP_PHASE_OPEN = 0,
    AUTOMAP_PHASE_DRAW = 1,
    AUTOMAP_PHASE_SCROLL = 2,
    AUTOMAP_PHASE_CLOSE = 3
} AutomapPhase;

typedef enum AutomapScroll {
    AUTOMAP_SCROLL_UP = 0,
    AUTOMAP_SCROLL_RIGHT = 1,
    AUTOMAP_SCROLL_DOWN = 2,
    AUTOMAP_SCROLL_LEFT = 3
} AutomapScroll;

typedef enum AutomapScrollBlock {
    AUTOMAP_BLOCK_NONE = 0,
    AUTOMAP_BLOCK_LEFT = 1,
    AUTOMAP_BLOCK_RIGHT = 2,
    AUTOMAP_BLOCK_UP = 4,
    AUTOMAP_BLOCK_DOWN = 8
} AutomapScrollBlock;

void MarkAutomapCell(i16 area, i16 level, i16 x, i16 y);

void RotateAutomapRegion(i16 x, i16 y, i16 direction, i16* left, i16* top, i16* width, i16* height);
void TransformAutomapPoint(i16* x, i16* y);
void DrawAutomapMark(i16 mark, i16 x, i16 y);
void DrawAutomapTile(i16 tile, i16 x, i16 y);
void DrawMapOverlayTile(i16 tile, i16 x, i16 y);
void DrawAutomapRegion(i16 x, i16 y, i16 width, i16 height, i16 across, i16 along);
b16 DrawAutomapViewport(MapPosition position);
void UpdateAutomapScrollPanel(void);
b16 RunAutomapState(void);

// clang-format off
typedef enum AutomapDetail {
    AUTOMAP_DETAIL_NONE = 0,
    AUTOMAP_DETAIL_BASIC = 1,
    AUTOMAP_DETAIL_NPCS = 2,
    AUTOMAP_DETAIL_OBJECTS = 3,
} AutomapDetail;

typedef struct AutomapIcon {
    u8 code;
    u8 mark;
    u8 detail;
} AutomapIcon;
// clang-format on

void DrawAutomapCellIcon(u8 code, i16 x, i16 y);

void DrawMapOverlay(MapPosition position);

#endif
