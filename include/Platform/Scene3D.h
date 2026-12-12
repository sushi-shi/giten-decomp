#ifndef GITEN_PLATFORM_SCENE3D_H
#define GITEN_PLATFORM_SCENE3D_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/CellCode.h>
#include <Game/GameStateId.h>
#include <Game/PartyStep.h>
#include <Game/ViewDirection.h>
#include <Game/WallKind.h>
#include <Gfx/DDError.h>
#include <Gfx/EnemyPicture.h>
#include <Gfx/ScreenDimensions.h>
#include <Gfx/ScreenLayer.h>
#include <Gfx/Sprite.h>
#include <Gfx/WorldMap.h>
#include <Input/Mouse.h>
#include <Platform/D3DApp.h>
#include <Platform/D3DMath.h>
#include <Platform/Direct3D.h>

#include <string.h>

extern D3DRECT g_viewClearRect;

extern Picture g_fightBannerPicture;

extern b32 g_fixedLighting;

extern i32 g_viewDirection;

extern D3DVALUE g_billboardX;
extern D3DVALUE g_billboardZ;

extern b32 g_boxOpening;
extern struct TreasureBox* g_openingBox;

extern D3DVECTOR g_cameraFrom;
extern D3DVECTOR g_cameraAt;

extern D3DMATRIX g_viewMatrix;
extern D3DMATRIX g_projectionMatrix;

extern RECT g_dragRect;

extern D3DCOLOR g_fadeColor;

void DrawDragOutline(void);
void DrawScreenFade(void);

void BlitFieldBackground(void);

void DrawHotspotMarks(void);

#define MARK_SIZE 96
#define MARK_HALF 48
#define MARK_STEPS 4
#define MARK_RIGHT 592
#define MARK_BOTTOM 280

void BlitScreenLayers(i32 first, i32 last, u32 flags);

#define BLIT_LAYERS_ORDERED 0x80000000

i32 BlitTextPlanes(i32 first, i32 last, u32 skip);

#define SKIP_TEXT_PLANE(plane) (1u << (plane))

#define TEXT_PLANE_SCENE_HIDDEN 31

extern struct ScreenLayer* g_layerStack[SCREEN_LAYER_COUNT];

#define STATUS_PHASE_NO_LAYERS 3

i32 DrawSprites(void);

void DrawSceneSprites(void);

void DrawSceneOverlay(void);

void RenderFieldView(BOOL draw);
void DrawMouseCursor(void);
void RenderStatusMode(BOOL draw);
void RenderLayersMode(BOOL draw);
void RenderNothing(BOOL draw);

void RenderFrame(void);

#define RENDER_MODE_MASK 0x0f

void RenderEventMode(BOOL draw);
void RenderViewMode(BOOL draw);
void RenderPanelMode(BOOL draw);

struct MapScreenOffset {
    i16 x;
    i16 y;
};
extern MapScreenOffset g_mapScreenOffsets[MAP_SCREEN_COUNT];
void RenderFieldMode(BOOL draw);

u8 PollInput(void);

extern i32 g_hotspotObject;
extern i32 g_hotspotCellX;
extern i32 g_hotspotCellY;

typedef enum CameraMoveState {
    MOVE_STATE_NONE = 0,
    MOVE_STATE_STEP = 1,
    MOVE_STATE_BACK = 2,
    MOVE_STATE_LEFT = 3,
    MOVE_STATE_RIGHT = 4,
    MOVE_STATE_TURN_LEFT = 5,
    MOVE_STATE_TURN_RIGHT = 6,
    MOVE_STATE_TURN_AROUND = 7,
    MOVE_STATE_TURN_FIRST = MOVE_STATE_TURN_LEFT,
    MOVE_STATE_TURN_LAST = MOVE_STATE_TURN_AROUND,
    MOVE_STATE_DOOR_AHEAD = 0x10,
    MOVE_STATE_DOOR_BACK = 0x20,
    MOVE_STATE_DOOR_LEFT = 0x40,
    MOVE_STATE_DOOR_RIGHT = 0x80,
    MOVE_STATE_DOOR_FIRST = MOVE_STATE_DOOR_AHEAD
} CameraMoveState;

extern u32 g_moveState;

#define MOVE_STATE_KIND 0x0f

extern Picture g_cursorPicture;
extern Picture g_busyCursorPicture;

extern RECT g_savedClipRect;

class CMidiStream;
extern CMidiStream* g_midiStream;

void BuildRoomGeometry(void);

void ResetCamera(void);
void RenderTBox(void);
void RenderNPC(BOOL ownCellOnly);
void RenderEnemy(BOOL shade, BOOL anyCell, BOOL byDistance);

extern u32 g_turnStep;

struct Mesh;
i32 AnimateDoor(struct Mesh* mesh);

extern struct Mesh g_doorMesh;

extern struct Mesh g_roomMesh;
extern struct Mesh g_wallMesh;

#define STAIRS_HALF_WIDTH 160
#define STAIRS_FAR 480

void DrawStairs(void);

#define ROOM_RADIUS 5
#define ROOM_SPAN 11
#define CELL_SIZE 320
#define WALL_TOP 324.0f

#define AREA_WRAP_X 0x36
#define AREA_WRAP_XY 0x38

#define MARKER_BITMAP_FIRST 0xf7
#define MARKER_BITMAP_PARTY 0xf6
#define CURSOR_IMAGE 0x2b5
#define BUSY_CURSOR_IMAGE 0x2b6

extern Picture g_targetPicture;
extern Picture g_whitePicture;
extern Picture g_mapMarkerPicture;
extern Picture g_statusPortraitPicture;
extern Picture g_centerFieldMessagePicture;
extern Picture g_leftFieldMessagePicture;
extern Picture g_rightFieldMessagePicture;
extern Picture g_effectFramePicture;
extern Picture g_backdropPicture;
extern Picture g_spritePicture;

#define DrawScreenQuad(device, vertices)                                                           \
    IDirect3DDevice2_DrawPrimitive(                                                                \
        device,                                                                                    \
        D3DPT_TRIANGLEFAN,                                                                         \
        D3DVT_TLVERTEX,                                                                            \
        vertices,                                                                                  \
        4,                                                                                         \
        D3DDP_DONOTUPDATEEXTENTS                                                                   \
    )

#define DrawLitQuad(vertices)                                                                      \
    IDirect3DDevice2_DrawPrimitive(                                                                \
        g_d3dDevice,                                                                               \
        D3DPT_TRIANGLEFAN,                                                                         \
        D3DVT_LVERTEX,                                                                             \
        vertices,                                                                                  \
        4,                                                                                         \
        D3DDP_DONOTUPDATEEXTENTS                                                                   \
    )

#define SetQuadColor(vertices, value)                                                              \
    ((vertices)[0].color = (vertices)[1].color = (vertices)[2].color = (vertices)[3].color =       \
         (value))

#define SetQuadSpecular(vertices, value)                                                           \
    ((vertices)[0].specular = (vertices)[1].specular = (vertices)[2].specular =                    \
         (vertices)[3].specular = (value))

#define MakeBillboardCameraRelative(offsetX, offsetZ)                                              \
    do {                                                                                           \
        (offsetX) -= static_cast<int>(g_cameraAt.x);                                               \
        (offsetZ) -= static_cast<int>(g_cameraAt.z);                                               \
    } while (0)

#define GetBillboardDistance(x, z) sqrt(static_cast<double>((x) * (x) + (z) * (z)))

#define TranslateBillboard(vertices, offsetX, offsetZ)                                             \
    do {                                                                                           \
        (vertices)[0].x += (offsetX);                                                              \
        (vertices)[1].x += (offsetX);                                                              \
        (vertices)[2].x += (offsetX);                                                              \
        (vertices)[3].x += (offsetX);                                                              \
        (vertices)[0].z += (offsetZ);                                                              \
        (vertices)[1].z += (offsetZ);                                                              \
        (vertices)[2].z += (offsetZ);                                                              \
        (vertices)[3].z += (offsetZ);                                                              \
    } while (0)

#define ProjectBillboardRect(rect, vertices, corner, screen)                                       \
    do {                                                                                           \
        (corner).x = (vertices)[0].x;                                                              \
        (corner).y = (vertices)[0].y;                                                              \
        (corner).z = (vertices)[0].z;                                                              \
        ProjectVector(&g_viewMatrix, &(corner), &(screen));                                        \
        (rect).left = static_cast<LONG>((screen).x);                                               \
        (rect).top = static_cast<LONG>((screen).y);                                                \
        (corner).x = (vertices)[2].x;                                                              \
        (corner).y = (vertices)[2].y;                                                              \
        (corner).z = (vertices)[2].z;                                                              \
        ProjectVector(&g_viewMatrix, &(corner), &(screen));                                        \
        (rect).right = static_cast<LONG>((screen).x);                                              \
        (rect).bottom = static_cast<LONG>((screen).y);                                             \
    } while (0)

#define GetEffectBitmapOffsetX(bitmap) static_cast<i8>((bitmap)->file.bfReserved1)
#define GetEffectBitmapOffsetY(bitmap) static_cast<i8>((bitmap)->file.bfReserved1 >> 8)

#define InitEffectBlitFx(effect, imageCode)                                                        \
    do {                                                                                           \
        ZeroMemory(&(effect), sizeof((effect)));                                                   \
        (effect).dwSize = sizeof((effect));                                                        \
        if ((imageCode).mirrorHorizontal) {                                                        \
            (effect).dwDDFX |= DDBLTFX_MIRRORLEFTRIGHT;                                            \
        }                                                                                          \
        if ((imageCode).mirrorVertical) {                                                          \
            (effect).dwDDFX |= DDBLTFX_MIRRORUPDOWN;                                               \
        }                                                                                          \
    } while (0)

b32 LoadGraphics(void);

b32 CreateScreenLayer(i32 slot);
void FreeScreenLayers(void);
void UpdateLayerPanels(void);
i32 LayerAtPoint(u32 x, u32 y);
i32 LayerIndexAtPoint(u32 x, u32 y);
b32 PadButtonAtPoint(u32 x, u32 y);
b32 ClickPanelCommand(u32 y);
void ReleasePartyPanel(i32 slot, b32 dragged);
void PlaceDraggedLayer(i32 slot);

#define PAD_SIZE 96
#define PAD_CELL 32
#define PANEL_LINES 8
#define PANEL_LINE_HEIGHT 24
#define PANEL_ROW_SPLIT 408
#define PANEL_COLUMN_SPLIT 216
#define PANEL_COLUMN_SPLIT2 424
#define DRAGGED_LAYER_FIRST 4
#define DRAGGED_LAYER_END 8

extern POINT g_cursorPos;

extern POINT g_dragOffset;

void HandleInput(u8 buttons);

void ReleaseGraphics(void);

typedef enum NavPadButton {
    PAD_RELEASED = -1,
    PAD_NONE = 0,
    PAD_FORWARD = 1,
    PAD_BACK = 2,
    PAD_LEFT = 3,
    PAD_RIGHT = 4,
    PAD_FIRST = PAD_FORWARD,
    PAD_LAST = PAD_RIGHT
} NavPadButton;

void PressPadButton(i32 button, BOOL pressed);

b32 DrawPadButton(LPDIRECTDRAWSURFACE surface, i32 button, b32 pressed);

extern i32 g_heldPadButton;
void RepeatPadMove(BOOL turn);

#define MENU_BAR_TOP 4
#define MENU_BAR_BOTTOM 28
#define MENU_BUTTON_WIDTH 24
#define MENU_BUTTON_COUNT 7
#define MENU_BUTTON_AUTOMAP 5
#define MENU_BUTTON_FIELD_MENU 6
#define MENU_LAYER_OFFSET 3

struct MenuButtonImages {
    u16 up;
    u16 pressed;
};

i32 ClickMenuBar(u32 x, u32 y);

extern MenuButtonImages g_menuButtonImages[MENU_BUTTON_COUNT];
extern u32 g_menuButtonX[MENU_BUTTON_COUNT];
extern u16 g_compassImages[4];

extern u16 g_layerImages[16];
extern u16 g_panelImages[8];
extern MenuButtonImages g_commandImages[10];
extern u16 g_iconLayerImages[28];
extern u16 g_padImages[4][2];
extern u16 g_statusImages[10];
extern u16 g_statBarMarkImages[5];
extern u16 g_fusionSummaryImages[17][3];
extern u16 g_mapTileImages[84];
extern u16 g_mapMarkImages[28];

extern u16 g_textPlaneImages[40];

b32 MoveForwardCommand(i16 nextPhase);
b32 MoveRightCommand(i16 nextPhase);
b32 MoveBackCommand(i16 nextPhase);
b32 MoveLeftCommand(i16 nextPhase);
b32 TurnRightCommand(i16 nextPhase);
b32 TurnAroundCommand(i16 nextPhase);
b32 TurnLeftCommand(i16 nextPhase);

#define CELL_PAIR 2
#define SPREAD_SLOTS 3
#define SPREAD_SLOT_LEFT 2

#endif
