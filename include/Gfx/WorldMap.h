#ifndef GITEN_GFX_WORLDMAP_H
#define GITEN_GFX_WORLDMAP_H

#include <EnumDomain.h>
#include <Ints.h>

#define MAP_SCREEN_COUNT 6
#define MAP_MARKER_MAX_X 636
#define MAP_MARKER_MAX_Y 324
#define WORLD_MAP_EDGE_MARGIN 16
#define WORLD_MAP_MARKER_SIZE 6
#define WORLD_MAP_MARKER_ANCHOR 3

#define AUTOMAP_CANVAS_SIZE 128
#define AUTOMAP_CONTENT_MARGIN 8
#define AUTOMAP_CONTENT_PIXELS 112
#define AUTOMAP_CELL_PIXELS 8
#define AUTOMAP_CENTER_CELL 7
#define AUTOMAP_PREVIEW_END 119
#define WORLD_MAP_PREVIEW_SIZE 13
#define WORLD_MAP_PREVIEW_OFFSET 7

// Palette slots sampled from the original marker bitmaps after conversion.
GZ_ENUM_CONST_BEGIN(WorldMapMarkerColorSlots)
    WORLD_MAP_MARKER_LIGHT_GREEN = 0,
    WORLD_MAP_MARKER_DARK_GREEN = 1,
    WORLD_MAP_MARKER_WHITE = 2,
    WORLD_MAP_MARKER_RED = 3,
    WORLD_MAP_MARKER_COLOR_COUNT = 4
GZ_ENUM_CONST_END(WorldMapMarkerColorSlots)

// @identity-TODO: marker colors establish the codes, not their terrain identities.
GZ_ENUM_BEGIN_SPLIT(WorldMapColorCode, u8)
    WORLD_MAP_CODE_UNRECOGNIZED = 0,
    WORLD_MAP_CODE_LIGHT_GREEN = 15,
    WORLD_MAP_CODE_DARK_GREEN = 2,
    WORLD_MAP_CODE_WHITE = 4,
    WORLD_MAP_CODE_RED = 5
GZ_ENUM_END_SPLIT(WorldMapColorCode)

#endif // GITEN_GFX_WORLDMAP_H
