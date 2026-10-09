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

// Game functions and data the platform layer uses that their owners' headers
// do not declare yet; kept here because adding them there shifts the TU
// state of the C units including those headers (docs/patterns/
// tu-state-probe-family-decides-reachability.md).

// Set when DirectSound opened (InitDirectX); sound effects and music play
// only then.
extern b32 g_soundEnabled;

// Draws the map overlay at the party's position.
void DrawFieldView(void);

i16 GetFieldBattleActive(void);

// Codegen constraint: also declared in <Gfx/Sprite.h>, its owner; kept here
// for the platform layer's TU state.
RVA_DECL(0x000586d0)
void UnplaceAllSprites(void);

// Releases the 16 image surfaces of sprite slot `slot`.
RVA_DECL(0x00058820)
void FreeSpriteImages(i16 slot);

// Completes the party's step through a door once it has opened.
// @identity-TODO: read from its only caller (AnimateDoor) and its g_party.field use.
void FinishDoorStep(void);

// The current area's NPCs.
i16 GetAreaNpcCount(void);

// Whether `npc` has left (its event flag is set).
b32 IsAreaNpcGone(i16 npc);

// The cell (x, y) of `npc`.
i16* GetAreaNpcCell(i16 npc);

// The object-texture slot of `npc` (0..5).
i16 GetAreaNpcTextureSlot(i16 npc);

struct AreaNpc;
struct AreaNpc* GetAreaNpc(i16 npc);

// From Game/StateStack.h, declared here until that owner header is included.
i16 NextGamePhase(void);
GZ_ENUM_RETURN(GameStateId, i16) GetGameState(void);
u16 GetGamePhase(void);

// The party's world-map marker: which of the six map screens shows it (-1
// off the map) and its point on that screen.
// If no loaded screen contains it, returns the calculated map block index.
i16 GetWorldMapMarker(i16* x, i16* y);

// Nonzero on odd world-map layers (s_mapLayer & 1), where the map overlay
// draws under the party marker.
// @identity-TODO: what the layer bit means is unrecovered.
i16 IsOddMapLayer(void);

// Whether one of the 16 live objects is within reach of the party.
b32 AnyObjectInReach(void);

// Draws visible field messages in the left, center and right bands.
void UpdateFieldHud(i16 x, i16 y, i16 direction);

// Picture surface allocation is skipped when one already exists. A newly
// allocated palettized surface receives the raw palette-key index; a direct-
// color surface receives a zero key regardless of that argument.
struct Picture;
struct IDirectDrawSurface;
RVA_DECL(0x00057380)
b32 EnsurePictureSurface(
    struct Picture* picture,
    i32 width,
    i32 height,
    i32 surfaceWidth,
    i32 surfaceHeight,
    i32 paletteKeyIndex
);
RVA_DECL(0x00057520)
b32 LoadPictureFile(struct Picture* picture, const char* path);
RVA_DECL(0x000572e0)
b32 DrawResourceBitmap(struct IDirectDrawSurface* surface, u16 bitmap);
// Frees text plane `plane` (returns -1), and the font's glyph scratch
// surface (font.cpp).
i16 FreeTextPlane(u16 plane);
void FreeGlyphSurface(void);

void RedrawPartyStatus(void);

// Selects the nearest opaque hotspot under a view click.
RVA_DECL(0x00059180)
b32 ClickHotspotAt(i32 x, i32 y);

// Copies a square through GDI and uses its first pixel as the source colour key.
struct IDirectDrawSurface;
RVA_DECL(0x000590a0)
void CopySurfaceSquare(
    struct IDirectDrawSurface* dest,
    struct IDirectDrawSurface* source,
    i32 size
);

// The font's 1x1 glyph scratch surface, and text drawn onto a layer's canvas
// (font.cpp).
b32 CreateGlyphSurface(void);
void DrawLayerText(i16 layer, i16 x, i16 y, const char* text, i32 attr);

// The colours of the four world-map marker bitmaps, read back from the marker
// picture.
// @identity-TODO: native word access at four-byte stride leaves the second
// word's original role unproved.
struct MarkerColor {
    u16 color;
    u16 reserved;
};
extern struct MarkerColor g_markerColors[WORLD_MAP_MARKER_COLOR_COUNT];

// Open the field menu and the automap (fieldscreen).
void OpenFieldMenu(void);
void OpenAutomap(void);

// The palette switches of the party's cell and of the cell ahead (fieldscreen).
void UpdateAreaPalette(void);
void UpdateViewPalette(void);

// Tries to step the party one cell in `direction` (MOVE_FORWARD..MOVE_LEFT,
// relative to its facing): STEP_BLOCKED (the bump sound plays), STEP_WALK,
// or STEP_DOOR when the cell's wall reports a door.
// @identity-TODO: read from its body only; the field TU owns it.
GZ_ENUM_RETURN(PartyStepResult, i16) StepParty(GZ_ENUM_PARAM(MoveCommand, i16) direction);

#endif // GITEN_PLATFORM_GAMECALLS_H
