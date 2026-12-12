#ifndef GITEN_GFX_SCENE_H
#define GITEN_GFX_SCENE_H

#include <rva.h>

#include <EnumDomain.h>
#include <Gfx/Bitmap.h>
#include <Gfx/Picture.h>
#include <Gfx/ScreenLayer.h>
#include <Gfx/WorldMap.h>

#define SCENE_PICTURE_FILE_BASE 0x5000

extern Picture g_scenePicture;

extern Picture g_viewCachePicture;

void ShowScenePicture(void);
void LoadScenePicture(BmpFile* bmp, u16 id);
void ClearScenePicture(void);

#define LoadRequestedScenePicture(request, bitmapSkip)                                             \
    do {                                                                                           \
        void* imageData = LoadImageBitmap(&(request), (bitmapSkip));                               \
        LoadScenePicture(imageData, (request).file);                                               \
        FreeImageFile(imageData);                                                                  \
    } while (0)

typedef struct WorldMapBlitRegion {
    i32 destX;
    i32 destY;
    i32 sourceX;
    i32 sourceY;
    i32 width;
    i32 height;
} WorldMapBlitRegion;

void LoadWorldMapTile(BmpFile* bmp, i16 slot);
void LoadWorldMapOverlay(BmpFile* bmp, i16 slot);
u8 ReadWorldMapColorCode(i16 x, i16 y, i16 slot, i16 layer);
typedef enum WorldMapHitFlags {
    WORLD_MAP_HIT_NONE = 0,
    WORLD_MAP_HIT_AUTOMAP_LAYER = 1,
    WORLD_MAP_HIT_MARKER_COLOR = 2
} WorldMapHitFlags;

i16 HitTestWorldMap(i16 x, i16 y, i16 layer);
b16 IsPartyMapMarkerNearEdge(i16 x, i16 y);
void DrawWorldMapPreview(i16 x, i16 y, i16 layer);

#endif
