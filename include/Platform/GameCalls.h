#ifndef GITEN_PLATFORM_GAMECALLS_H
#define GITEN_PLATFORM_GAMECALLS_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/Field.h>
#include <Game/GameLoop.h>
#include <Game/GameStateId.h>
#include <Game/MoveCommand.h>
#include <Game/PartyAction.h>
#include <Game/PartyStep.h>
#include <Game/ViewDirection.h>
#include <Gfx/Palette.h>
#include <Gfx/WorldMap.h>
#include <Ints.h>

extern b32 g_soundEnabled;

void DrawFieldView(void);

i16 GetFieldBattleActive(void);

void UnplaceAllSprites(void);

void FreeSpriteImages(i16 slot);

void FinishDoorStep(void);

i16 GetAreaNpcCount(void);

b32 IsAreaNpcGone(i16 npc);

i16* GetAreaNpcCell(i16 npc);

i16 GetAreaNpcTextureSlot(i16 npc);

struct AreaNpc;
struct AreaNpc* GetAreaNpc(i16 npc);

i16 NextGamePhase(void);
i16 GetGameState(void);
u16 GetGamePhase(void);

i16 GetWorldMapMarker(i16* x, i16* y);

i16 IsOddMapLayer(void);

b32 AnyObjectInReach(void);

void UpdateFieldHud(i16 x, i16 y, i16 direction);

struct Picture;
struct IDirectDrawSurface;
b32 EnsurePictureSurface(
    struct Picture* picture,
    i32 width,
    i32 height,
    i32 surfaceWidth,
    i32 surfaceHeight,
    i32 paletteKeyIndex
);
b32 LoadPictureFile(struct Picture* picture, const char* path);
b32 DrawResourceBitmap(struct IDirectDrawSurface* surface, u16 bitmap);
void FreeGlyphSurface(void);

void RedrawPartyStatus(void);

b32 ClickHotspotAt(i32 x, i32 y);

struct IDirectDrawSurface;
void CopySurfaceSquare(
    struct IDirectDrawSurface* dest,
    struct IDirectDrawSurface* source,
    i32 size
);

b32 CreateGlyphSurface(void);
void DrawLayerText(i16 layer, i16 x, i16 y, const char* text, i32 attr);

struct MarkerColor {
    u16 color;
    u16 reserved;
};
extern struct MarkerColor g_markerColors[WORLD_MAP_MARKER_COLOR_COUNT];

void OpenFieldMenu(void);
void OpenAutomap(void);

void UpdateAreaPalette(void);
void UpdateViewPalette(void);

i16 StepParty(i16 direction);

#endif
