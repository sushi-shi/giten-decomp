#include <rva.h>

#include <Gfx/DisplayConfig.h>
#include <Gfx/Texture.h>
#include <Giten/Resource.h>
#include <Platform/Com.h>
#include <Platform/CompatFrameTiming.h>
#include <Platform/GameApi.h>
#include <Platform/Ime.h>
#include <Platform/InputSound.h>
#include <Platform/Joystick.h>
#include <Platform/Mesh.h>
#include <Platform/Scene3D.h>
#include <Platform/WindowsX.h>
#include <Platform/WinMain.h>
#include <Platform/WinMainInternal.h>
#include <Platform/WinMM.h>
#include <Sound/MidiStream.h>
#include <Text/TextAttr.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef GITEN_BUGFIX
#include <Game/Clock.h>
#endif

#define SetDistanceLight(light, distance)                                                          \
    do {                                                                                           \
        if ((distance) < 640.0) {                                                                  \
            (light) = 1.0f;                                                                        \
        } else {                                                                                   \
            (light) = (320.0 - (distance) * 1.0 / 6.0) / ((distance) - 323.2);                     \
        }                                                                                          \
    } while (0)

HWND g_mainWindow;

RECT g_windowRect;

i32 g_selectedHotspot = HOTSPOT_NONE;

static i32 s_markedHotspot = HOTSPOT_NONE;

u16 g_layerImages[16] = {
    IDB_BITMAP68,
    0,
    0,
    IDB_BITMAP1,
    IDB_BITMAP2,
    IDB_BITMAP3,
    IDB_BITMAP4,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    IDB_BITMAP11,
    0
};

u16 g_panelImages[8] =
    {IDB_BITMAP326, IDB_BITMAP327, IDB_BITMAP329, IDB_BITMAP328, IDB_BITMAP330, 0, 0, 0};

MenuButtonImages g_menuButtonImages[MENU_BUTTON_COUNT] = {
    {IDB_BITMAP72, IDB_BITMAP71},
    {IDB_BITMAP76, IDB_BITMAP75},
    {IDB_BITMAP74, IDB_BITMAP73},
    {IDB_BITMAP78, IDB_BITMAP77},
    {IDB_BITMAP80, IDB_BITMAP79},
    {IDB_BITMAP297, IDB_BITMAP298},
    {IDB_BITMAP70, IDB_BITMAP69},
};

MenuButtonImages g_commandImages[10] = {
    {IDB_BITMAP33, IDB_BITMAP34},
    {IDB_BITMAP35, IDB_BITMAP36},
    {IDB_BITMAP39, IDB_BITMAP40},
    {IDB_BITMAP37, IDB_BITMAP38},
    {IDB_BITMAP31, IDB_BITMAP32},
    {IDB_BITMAP43, IDB_BITMAP44},
    {IDB_BITMAP29, IDB_BITMAP30},
    {IDB_BITMAP41, IDB_BITMAP42},
    {IDB_BITMAP56, IDB_BITMAP57},
    {0, 0},
};

u16 g_iconLayerImages[28] = {
    IDB_BITMAP9,   IDB_BITMAP301, IDB_BITMAP302, IDB_BITMAP303, IDB_BITMAP304, IDB_BITMAP305,
    IDB_BITMAP306, IDB_BITMAP307, IDB_BITMAP308, IDB_BITMAP309, IDB_BITMAP310, IDB_BITMAP311,
    IDB_BITMAP312, IDB_BITMAP313, IDB_BITMAP10,  IDB_BITMAP314, IDB_BITMAP315, IDB_BITMAP316,
    IDB_BITMAP317, IDB_BITMAP318, IDB_BITMAP319, IDB_BITMAP320, IDB_BITMAP321, IDB_BITMAP322,
    IDB_BITMAP323, IDB_BITMAP324, IDB_BITMAP325, IDB_BITMAP300,
};

u16 g_compassImages[4] = {IDB_BITMAP5, IDB_BITMAP7, IDB_BITMAP6, IDB_BITMAP8};

u16 g_padImages[4][2] = {
    {IDB_BITMAP20, IDB_BITMAP19},
    {IDB_BITMAP21, IDB_BITMAP22},
    {IDB_BITMAP25, IDB_BITMAP26},
    {IDB_BITMAP23, IDB_BITMAP24}
};

u16 g_textPlaneImages[40] = {
    IDB_BITMAP12,
    IDB_BITMAP172,
    IDB_BITMAP173,
    IDB_BITMAP174,
    IDB_BITMAP175,
    IDB_BITMAP176,
    IDB_BITMAP177,
    IDB_BITMAP178,
    IDB_BITMAP178,
    IDB_BITMAP179,
    IDB_BITMAP180,
    IDB_BITMAP178,
    IDB_BITMAP346,
    0,
    IDB_BITMAP16,
    IDB_BITMAP17,
    IDB_BITMAP13,
    IDB_BITMAP181,
    IDB_BITMAP182,
    IDB_BITMAP183,
    0,
    IDB_BITMAP184,
    0,
    0,
    0,
    IDB_BITMAP185,
    IDB_BITMAP186,
    0,
    IDB_BITMAP187,
    0,
    IDB_BITMAP18,
    IDB_BITMAP299,
    IDB_BITMAP188,
    IDB_BITMAP189,
    IDB_BITMAP190,
    IDB_BITMAP331,
    IDB_BITMAP191,
    0,
    0,
    0
};

u16 g_statusImages[10] = {
    IDB_BITMAP67,
    IDB_BITMAP62,
    IDB_BITMAP58,
    IDB_BITMAP63,
    IDB_BITMAP59,
    IDB_BITMAP64,
    IDB_BITMAP61,
    IDB_BITMAP66,
    IDB_BITMAP65,
    IDB_BITMAP60
};

u16 g_statBarMarkImages[5] = {IDB_BITMAP47, IDB_BITMAP46, IDB_BITMAP45, IDB_BITMAP49, IDB_BITMAP48};

u16 g_fusionSummaryImages[17][3] = {
    {IDB_BITMAP81, IDB_BITMAP83, IDB_BITMAP82},
    {IDB_BITMAP84, IDB_BITMAP86, IDB_BITMAP85},
    {IDB_BITMAP87, IDB_BITMAP89, IDB_BITMAP88},
    {IDB_BITMAP90, IDB_BITMAP92, IDB_BITMAP91},
    {IDB_BITMAP93, IDB_BITMAP95, IDB_BITMAP94},
    {IDB_BITMAP96, IDB_BITMAP98, IDB_BITMAP97},
    {IDB_BITMAP99, IDB_BITMAP101, IDB_BITMAP100},
    {IDB_BITMAP102, IDB_BITMAP104, IDB_BITMAP103},
    {IDB_BITMAP105, IDB_BITMAP107, IDB_BITMAP106},
    {IDB_BITMAP108, IDB_BITMAP110, IDB_BITMAP109},
    {IDB_BITMAP111, IDB_BITMAP113, IDB_BITMAP112},
    {IDB_BITMAP114, IDB_BITMAP116, IDB_BITMAP115},
    {IDB_BITMAP117, IDB_BITMAP119, IDB_BITMAP118},
    {IDB_BITMAP120, IDB_BITMAP122, IDB_BITMAP121},
    {IDB_BITMAP123, IDB_BITMAP125, IDB_BITMAP124},
    {IDB_BITMAP126, IDB_BITMAP126, IDB_BITMAP126},
    {IDB_BITMAP127, IDB_BITMAP127, IDB_BITMAP127},
};

u16 g_mapTileImages[84] = {
    IDB_BITMAP272,
    IDB_BITMAP193,
    IDB_BITMAP194,
    IDB_BITMAP195,
    IDB_BITMAP196,
    IDB_BITMAP197,
    IDB_BITMAP198,
    IDB_BITMAP199,
    IDB_BITMAP200,
    IDB_BITMAP201,
    IDB_BITMAP202,
    IDB_BITMAP203,
    IDB_BITMAP204,
    IDB_BITMAP205,
    IDB_BITMAP206,
    IDB_BITMAP207,
    IDB_BITMAP208,
    IDB_BITMAP209,
    IDB_BITMAP210,
    IDB_BITMAP211,
    IDB_BITMAP212,
    IDB_BITMAP213,
    IDB_BITMAP214,
    IDB_BITMAP215,
    IDB_BITMAP216,
    IDB_BITMAP217,
    IDB_BITMAP218,
    IDB_BITMAP219,
    IDB_BITMAP220,
    IDB_BITMAP221,
    IDB_BITMAP222,
    IDB_BITMAP223,
    IDB_BITMAP224,
    IDB_BITMAP225,
    IDB_BITMAP226,
    IDB_BITMAP227,
    IDB_BITMAP228,
    IDB_BITMAP229,
    IDB_BITMAP230,
    IDB_BITMAP231,
    IDB_BITMAP232,
    IDB_BITMAP233,
    IDB_BITMAP234,
    IDB_BITMAP235,
    IDB_BITMAP236,
    IDB_BITMAP237,
    IDB_BITMAP238,
    IDB_BITMAP239,
    IDB_BITMAP240,
    IDB_BITMAP241,
    IDB_BITMAP242,
    IDB_BITMAP243,
    IDB_BITMAP244,
    IDB_BITMAP245,
    IDB_BITMAP246,
    IDB_BITMAP247,
    IDB_BITMAP248,
    IDB_BITMAP249,
    IDB_BITMAP250,
    IDB_BITMAP251,
    IDB_BITMAP252,
    IDB_BITMAP253,
    IDB_BITMAP254,
    IDB_BITMAP255,
    IDB_BITMAP256,
    IDB_BITMAP257,
    IDB_BITMAP258,
    IDB_BITMAP259,
    IDB_BITMAP260,
    IDB_BITMAP261,
    IDB_BITMAP262,
    IDB_BITMAP263,
    IDB_BITMAP264,
    IDB_BITMAP265,
    IDB_BITMAP266,
    IDB_BITMAP267,
    IDB_BITMAP268,
    IDB_BITMAP269,
    IDB_BITMAP270,
    IDB_BITMAP271,
    IDB_BITMAP192,
    0,
    0,
    0,
};

u16 g_mapMarkImages[28] = {
    IDB_BITMAP296,
    IDB_BITMAP294,
    IDB_BITMAP295,
    IDB_BITMAP293,
    IDB_BITMAP285,
    IDB_BITMAP279,
    IDB_BITMAP287,
    IDB_BITMAP280,
    IDB_BITMAP291,
    IDB_BITMAP276,
    IDB_BITMAP278,
    IDB_BITMAP284,
    IDB_BITMAP275,
    IDB_BITMAP273,
    IDB_BITMAP281,
    IDB_BITMAP277,
    IDB_BITMAP283,
    IDB_BITMAP282,
    IDB_BITMAP288,
    IDB_BITMAP286,
    IDB_BITMAP292,
    IDB_BITMAP274,
    IDB_BITMAP290,
    IDB_BITMAP289,
    IDB_BITMAP272,
    0,
    0,
    0,
};

u32 g_menuButtonX[MENU_BUTTON_COUNT] = {8, 40, 72, 104, 136, 168, 200};

MapScreenOffset g_mapScreenOffsets[MAP_SCREEN_COUNT] = {
    {-112, -36},
    {176, -36},
    {464, -36},
    {-112, 164},
    {176, 164},
    {464, 164},
};

JoystickKey g_joystickKeys[8] = {
    {JOY_UP, VK_UP},
    {JOY_DOWN, VK_DOWN},
    {JOY_LEFT, VK_LEFT},
    {JOY_RIGHT, VK_RIGHT},
    {1 << JOY_BUTTON_SHIFT, VK_RETURN},
    {2 << JOY_BUTTON_SHIFT, VK_SPACE},
    {4 << JOY_BUTTON_SHIFT, VK_SHIFT},
    {0, 0},
};

static D3DVALUE s_turnSine[32] = {
    0.0f,      0.052336f, 0.104528f, 0.156434f, 0.207912f, 0.258819f, 0.309017f, 0.358368f,
    0.406737f, 0.45399f,  0.5f,      0.544639f, 0.587785f, 0.62932f,  0.669131f, 0.707107f,
    0.743145f, 0.777146f, 0.809017f, 0.838671f, 0.866025f, 0.891007f, 0.913545f, 0.93358f,
    0.951057f, 0.965926f, 0.978148f, 0.987688f, 0.994522f, 0.99863f,  1.0f,      0.0f,
};

static D3DVALUE s_hardwareAtlasUV[4][4][2] = {
    {{0.502f, 0.502f}, {0.998f, 0.502f}, {0.998f, 0.998f}, {0.502f, 0.998f}},
    {{0.002f, 0.002f}, {0.498f, 0.002f}, {0.498f, 0.498f}, {0.002f, 0.498f}},
    {{0.502f, 0.002f}, {0.998f, 0.002f}, {0.502f, 0.498f}, {0.998f, 0.498f}},
    {{0.002f, 0.502f}, {0.498f, 0.502f}, {0.002f, 0.998f}, {0.498f, 0.998f}}
};

static D3DVALUE s_softwareAtlasUV[4][4][2] = {
    {{0.506f, 0.506f}, {0.994f, 0.506f}, {0.994f, 0.994f}, {0.506f, 0.994f}},
    {{0.006f, 0.006f}, {0.494f, 0.006f}, {0.494f, 0.494f}, {0.006f, 0.494f}},
    {{0.506f, 0.006f}, {0.994f, 0.006f}, {0.506f, 0.494f}, {0.994f, 0.494f}},
    {{0.006f, 0.506f}, {0.494f, 0.506f}, {0.006f, 0.994f}, {0.494f, 0.994f}}
};

static b32 s_busyCursor = true;

static i16 s_requestedMusicTrack = MUSIC_TRACK_NONE;

static const char* s_musicFiles[26] = {
    "s\\sm000.mds", "s\\sm001.mds", "s\\sm002.mds", "s\\sm003.mds", "s\\sm004.mds", "s\\sm005.mds",
    "s\\sm006.mds", "s\\sm007.mds", "s\\sm008.mds", "s\\sm009.mds", "s\\sm00a.mds", "s\\sm00b.mds",
    "s\\sm00c.mds", "s\\sm00d.mds", "s\\sm00e.mds", "s\\sm00f.mds", "s\\sm010.mds", "s\\sm011.mds",
    "s\\bgm00.mds", "s\\bgm01.mds", "s\\bgm02.mds", "s\\bgm03.mds", "s\\bgm04.mds", "s\\bgm05.mds",
    NULL,           NULL,
};

static BOOL (*s_moveCommands[8])(i16 nextPhase) = {
    MoveForwardCommand,
    MoveRightCommand,
    MoveBackCommand,
    MoveLeftCommand,
    TurnRightCommand,
    TurnAroundCommand,
    TurnLeftCommand,
    NoMoveCommand,
};

static BOOL (*s_moveSteps[16])(D3DVALUE* progress) = {
    NoMoveStep,
    SlideForwardStep,
    SlideBackStep,
    SlideLeftStep,
    SlideRightStep,
    TurnLeftStep,
    TurnRightStep,
    TurnAroundStep,
    NoMoveStep,
    NoMoveStep,
    NoMoveStep,
    NoMoveStep,
    NoMoveStep,
    NoMoveStep,
    NoMoveStep,
    NoMoveStep,
};

static i32 s_movePadButtons[8] = {
    PAD_NONE,
    PAD_FORWARD,
    PAD_BACK,
    PAD_LEFT,
    PAD_RIGHT,
    PAD_LEFT,
    PAD_RIGHT,
    PAD_BACK,
};

static i32 s_doorCorners[4][4][2] = {
    {{-1, 1}, {1, 1}, {1, 1}, {-1, 1}},
    {{1, 1}, {1, -1}, {1, -1}, {1, 1}},
    {{1, -1}, {-1, -1}, {-1, -1}, {1, -1}},
    {{-1, -1}, {-1, 1}, {-1, 1}, {-1, -1}},
};

static i32 s_doorWidths[16] = {
    120,
    113,
    105,
    98,
    90,
    83,
    75,
    68,
    60,
    53,
    45,
    38,
    30,
    23,
    15,
    8,
};

static D3DVALUE s_doorEdgeU[16] = {
    0.2f,
    0.1875f,
    0.175f,
    0.1625f,
    0.15f,
    0.1375f,
    0.125f,
    0.1125f,
    0.1f,
    0.0875f,
    0.075f,
    0.0625f,
    0.05f,
    0.0375f,
    0.025f,
    0.0125f,
};

static D3DVALUE s_boxUV[4][4][2] = {
    {{0.01f, 0.01f}, {0.49f, 0.01f}, {0.49f, 0.49f}, {0.01f, 0.49f}},
    {{0.51f, 0.01f}, {0.99f, 0.01f}, {0.99f, 0.49f}, {0.51f, 0.49f}},
    {{0.01f, 0.51f}, {0.49f, 0.51f}, {0.49f, 0.99f}, {0.01f, 0.99f}},
    {{0.51f, 0.51f}, {0.99f, 0.51f}, {0.99f, 0.99f}, {0.51f, 0.99f}},
};

static i32 s_objectVanishSizes[OBJECT_VANISH_FRAME_COUNT][2] = {
    {128, 232},
    {128, 184},
    {128, 136},
    {128, 88},
    {112, 40},
    {80, 64},
    {48, 128},
    {16, 256},
};

static i16 s_turnImageCodesRight[8] = {2, -1, 0, 1, -1, -1, 0, 0};

static i16 s_turnImageCodesLeft[8] = {0, 1, 2, -1, 1, 1, 0, 0};

static i32 s_layerOrder[8] = {
    SCREEN_LAYER_TEXT,
    SCREEN_LAYER_FIRST_PANEL,
    static_cast<i32>(SCREEN_LAYER_FIRST_PANEL + 1),
    static_cast<i32>(SCREEN_LAYER_FIRST_PANEL + 2),
    static_cast<i32>(SCREEN_LAYER_FIRST_PANEL + 3),
    static_cast<i32>(SCREEN_LAYER_FIRST_PANEL + 4),
    static_cast<i32>(SCREEN_LAYER_FIRST_PANEL + 5),
    SCREEN_LAYER_MENU_BAR
};

static void (*s_renderModes[16])(BOOL draw) = {
    RenderEventMode,
    RenderViewMode,
    RenderSceneMode,
    RenderFieldView,
    RenderPictureMode,
    RenderPanelMode,
    RenderFieldMode,
    RenderBlankMode,
    RenderStatusMode,
    RenderLayersMode,
    RenderNothing,
    RenderNothing,
    RenderNothing,
    RenderNothing,
    RenderNothing,
    RenderNothing,
};

static i32 s_quadY[24] = {
    320, 320, 0, 0, 320, 320, 0, 0, 320, 320, 0,   0,
    320, 320, 0, 0, 320, 320, 0, 0, 320, 320, 284, 284,
};

static D3DVALUE s_quadUV[24][2] = {
    {0.0f, 0.0f},    {0.0f, 0.0f},      {0.0f, 0.0f},   {0.0f, 0.0f},      {0.0f, 0.505f},
    {0.25f, 0.505f}, {0.25f, 1.0f},     {0.0f, 1.0f},   {0.25f, 0.505f},   {0.5f, 0.505f},
    {0.5f, 1.0f},    {0.25f, 1.0f},     {0.0f, 0.505f}, {0.0625f, 0.505f}, {0.0625f, 1.0f},
    {0.0f, 1.0f},    {0.4375f, 0.505f}, {0.5f, 0.505f}, {0.5f, 1.0f},      {0.4375f, 1.0f},
    {0.0f, 0.505f},  {0.5f, 0.505f},    {0.5f, 0.563f}, {0.0f, 0.563f},
};

static u16 s_quadIndices[6] = {0, 1, 2, 0, 2, 3};

static i32 s_cellCorner[4][2] = {{-160, 160}, {160, 160}, {160, -160}, {-160, -160}};

static u16 s_floorIndices[6] = {0, 1, 2, 0, 2, 3};

static u16 s_ceilingIndices[6] = {0, 3, 2, 0, 2, 1};

static i32 s_cameraOffsets[4][2] = {{0, -160}, {-160, 0}, {0, 160}, {160, 0}};

static D3DVALUE s_billboardAxes[4][2] = {{-1.0f, 0.0f}, {0.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, -1.0f}};

static i32 s_wallCorners[8][2] = {
    {-161, 161},
    {161, 161},
    {161, 161},
    {161, -161},
    {161, -161},
    {-161, -161},
    {-161, -161},
    {-161, 161},
};

static u16 s_wallQuadIndices[6] = {0, 1, 3, 0, 3, 2};

static i32 s_pressedLayer = SCREEN_LAYER_NONE;

static i32 s_rightPressedLayer = SCREEN_LAYER_NONE;

Texture g_roomTexture;

Texture g_enemyTextures[FIELD_LAYER_COUNT][ENEMY_TEXTURE_FRAMES];

Hotspot g_hotspots[64];

Picture g_spriteImages[SPRITE_GROUP_COUNT][SPRITE_FRAME_COUNT];

Picture g_scenePicture;

SpriteSlot g_spriteSlots[SPRITE_SLOT_COUNT];

Texture g_objectTextures[OBJECT_TEXTURE_COUNT];

ScreenLayer* g_layerStack[SCREEN_LAYER_COUNT];

i16 g_spriteOrder[SPRITE_SLOT_COUNT];

POINT g_dragOffset;

u32 g_hotspotCount;

ScreenLayer* g_screenLayers[SCREEN_LAYER_COUNT];

TextPlane g_textPlanes[TEXT_PLANE_COUNT];

D3DVECTOR g_cameraFrom(0.0f, 160.0f, -160.0f);

D3DVECTOR g_cameraAt(0.0f, 160.0f, 0.0f);

D3DMATRIX g_viewMatrix;

D3DMATRIX g_projectionMatrix;

CIme g_ime;

i32 g_viewDirection;

b32 g_fixedLighting;

static b32 s_layerDragging;

static i32 s_blankStep;

static u16 s_savedRenderMode;

i16 g_renderMode;

CMidiStream* g_midiStream;

static b32 s_immediateInput;

i32 g_heldPadButton = PAD_NONE;

Picture g_spritePicture = {0};

Picture g_statusPicture = {0};

static b32 s_dragMoved = false;

static b32 s_cursorArmed = false;

static i16 s_spriteMode = SPRITE_LAYERS_ALL;

#define INPUT_DELAY_FRAMES 60

static i16 s_frameCount = 0;

static i32 s_busyFrame = 0;

static b32 s_screenSaved = false;

static b32 s_halfTurned = false;

static b32 s_doorOpening = false;

static i32 s_doorFrame = 0;

static u32 s_markedCount = 0;

static i32 s_markFrame = 0;

static i32 s_keypadHighlightFrames = 0;

static i32 s_clickedButton = 0;

static char s_directXErrorCaption[] = "";

static char s_loadErrorCaption[] = "";

void DebugTrace(const char* message) {}

void* ReallocBlock(void* block, u16 size) {
    return realloc(block, size);
}

void* AllocCleared(u16 count, u16 size) {
    u32 bytes = count * size;
    void* block = new u8[bytes];

    if (block != NULL) {
        memset(block, 0, bytes);
    }
    return block;
}

void* AllocClearedLong(u16 count, u32 size) {
    u32 bytes = count * size;
    void* block = new u8[bytes];

    if (block != NULL) {
        memset(block, 0, bytes);
    }
    return block;
}

void* FreeBlock(void* block) {
    if (block != NULL) {
        delete static_cast<u8*>(block);
    }
    return NULL;
}

void ShowBusyCursor(void) {
    if (!GetFieldBattleActive() && !s_busyCursor) {
        s_busyCursor = true;
    }
}

void HideBusyCursor(void) {
    s_busyCursor = false;
}

void GetSavePath(char* path, i16 slot) {
    char name[64];

    GetWindowsDirectory(path, 256);
    sprintf(name, "\\save%.4x.dds", slot);
    strcat(path, name);
}

void RebuildViewScene(void) {
    BuildRoomGeometry();
    ResetCamera();
}

void CancelLayerDrag(void) {
    s_layerDragging = false;
}

i32 GetViewDirection(void) {
    return g_viewDirection;
}

void WaitMilliseconds(DWORD ms) {
    DWORD end = timeGetTime() + ms;

    do {
    } while (timeGetTime() < end);
}

void InvalidateSelectedHotspot(void) {
    g_selectedHotspot = HOTSPOT_NONE;
}

void ResetSprites(i16 mode) {
    i16 slot;

    s_spriteMode = mode;
    ClearScenePicture();
    for (slot = 0; slot < SPRITE_GROUP_COUNT; slot++) {
        FreeSpriteImages(slot);
    }
}

i16 GetSpriteMode(void) {
    return s_spriteMode;
}

void TickFrameCount(void) {
    s_frameCount++;
}

i16 GetFrameCount(void) {
    return s_frameCount;
}

void ResetFrameCount(void) {
    s_frameCount = 0;
}

RECT g_savedClipRect;

void ConfineCursor(void) {
    if (!GetClipCursor(&g_savedClipRect)) {
        if (!GetWindowRect(GetDesktopWindow(), &g_savedClipRect)) {
            ZeroMemory(&g_savedClipRect, sizeof(g_savedClipRect));
            return;
        }
    }
    if (!ClipCursor(&g_windowRect)) {
        ZeroMemory(&g_savedClipRect, sizeof(g_savedClipRect));
    }
}

void RestoreCursorClip(RECT* rect) {
    if (rect->right != 0) {
        ClipCursor(rect);
    }
}

void DrawMouseCursor(void) {
    POINT position;
    RECT source;

    source = g_cursorPicture.rect;
    GetCursorPos(&position);
    position.x -= 3;
    position.y -= 3;
    if (position.x < 0) {
        position.x = 0;
    }
    if (position.y < 0) {
        position.y = 0;
    }
    if (position.x > 608) {
        source.right = 640 - position.x;
    }
    if (position.y > 448) {
        source.bottom = 480 - position.y;
    }
    if (!s_cursorArmed) {
        s_cursorArmed = true;
        return;
    }
    if (!s_busyCursor) {
        g_renderTarget->BltFast(
            position.x,
            position.y,
            g_cursorPicture.surface,
            &source,
            DDBLTFAST_SRCCOLORKEY | DDBLTFAST_WAIT
        );
        return;
    }
    if (s_busyFrame > 7) {
        g_renderTarget->BltFast(
            position.x,
            position.y,
            g_busyCursorPicture.surface,
            &source,
            DDBLTFAST_SRCCOLORKEY | DDBLTFAST_WAIT
        );
    }
    s_busyFrame = (s_busyFrame + 1) & 15;
}

void DrawDebugText(const char* text, i32 x, i32 y) {
    HDC dc;

    g_renderTarget->GetDC(&dc);
    SetBkColor(dc, 0);
    SetTextColor(dc, RGB(0, 255, 0));
    TextOut(dc, x, y, text, strlen(text));
    g_renderTarget->ReleaseDC(dc);
}

void StopMusic(i16 unused) {
    if (g_midiStream != NULL) {
        g_midiStream->Stop();
    }
}

i16 PlayMusic(i16 track, i16 unused) {
    i16 previous;

    if (!g_soundEnabled) {
        return 0;
    }
    if (track < 0) {
        StopMusic(0);
    } else {
        if (s_requestedMusicTrack == track) {
            return s_requestedMusicTrack;
        }
        if (g_midiStream != NULL) {
            g_midiStream->Stop();
            delete g_midiStream;
            g_midiStream = NULL;
        }
        if (track < MUSIC_FILE_COUNT && s_musicFiles[track] != NULL) {
            g_midiStream = new CMidiStream;
            if (g_midiStream != NULL) {
                g_midiStream->Play(s_musicFiles[track], NULL, true, 100, NULL);
            }
        }
    }
    previous = s_requestedMusicTrack;
    s_requestedMusicTrack = track;
    return previous;
}

i16 GetRequestedMusicTrack(void) {
    return s_requestedMusicTrack;
}

void AllowImmediateInput(void) {
    s_immediateInput = true;
}

void ResetRenderMode(void) {
    g_renderMode = RENDER_MODE_EVENT;
    UnplaceAllSprites();
}

void SetViewRenderMode(void) {
    g_renderMode = RENDER_MODE_VIEW;
    ClearScenePicture();
}

void SetPanelRenderMode(void) {
    g_renderMode = RENDER_MODE_PANEL;
    g_screenLayers[SCREEN_LAYER_NAVIGATION]->visible = false;
}

void SetSceneRenderMode(void) {
    g_renderMode = RENDER_MODE_SCENE;
}

void EndSaveRenderMode(void) {
    if (g_renderMode == RENDER_MODE_SAVE) {
        g_renderMode = RENDER_MODE_SCENE;
    }
}

void SetPictureRenderMode(void) {
    g_renderMode = RENDER_MODE_PICTURE;
    ClearDisplaySurface(g_statusPicture.surface, NULL);
}

void RefreshScreenMode(void) {
    if (s_savedRenderMode == RENDER_MODE_VIEW) {
        SetViewRenderMode();
        return;
    }
    g_renderMode = RENDER_MODE_VIEW_FRAME;
}

void SaveScreenMode(void) {
    s_savedRenderMode = g_renderMode;
    g_selectedHotspot = HOTSPOT_NONE;
    s_screenSaved = true;
}

void RestoreScreenMode(void) {
    g_renderMode = static_cast<i16>(s_savedRenderMode);
    s_savedRenderMode = 0xffff;
    g_selectedHotspot = HOTSPOT_NONE;
    s_screenSaved = false;
}

void SetFieldRenderMode(void) {
    g_renderMode = RENDER_MODE_FIELD;
}

void SetStatusRenderMode(void) {
    g_renderMode = RENDER_MODE_STATUS;
}

void SetLayersRenderMode(void) {
    g_renderMode = RENDER_MODE_LAYERS;
}

void SetBlankRenderMode(void) {
    g_renderMode = RENDER_MODE_BLANK;
    s_blankStep = BLANK_STEP_NONE;
}

void SetBlankStep(i16 step) {
    s_blankStep = step;
}

void StepBlankRenderMode(void) {
    if (s_blankStep == BLANK_STEP_SECOND) {
        s_blankStep = BLANK_STEP_NONE;
        g_renderMode = RENDER_MODE_SCENE;
    } else if (s_blankStep == BLANK_STEP_FIRST) {
        s_blankStep = BLANK_STEP_SECOND;
        g_renderMode = RENDER_MODE_BLANK;
    }
}

i16 GetRenderMode(void) {
    return g_renderMode;
}

static b32 s_viewDirty;

static i16 s_fadeCountdown;

static i32 s_fadeAlpha;

b32 g_boxOpening;

static b32 s_screenCovered;

static b16 s_pendingNonNavigationRightClick;

i16 g_fadeMode;

D3DVALUE g_billboardX;

D3DVALUE g_billboardZ;

D3DCOLOR g_fadeColor;

i32 g_hotspotCellX;

i32 g_hotspotCellY;

u32 g_turnStep;

u32 g_moveState;

static D3DVALUE s_moveProgress;

static u32 s_lastMoveState;

TreasureBox* g_openingBox;

static BOOL s_viewChanged;

i32 g_hotspotObject;

static i16 s_fadeFramesPerAlphaStep;

void StartScreenFade(i16 mode, i16 framesPerAlphaStep) {
    if (g_fadeMode != SCREEN_FADE_NONE) {
        return;
    }
    if (s_screenCovered && !IsScreenFadeIn(mode)) {
        return;
    }
    g_fadeMode = mode;
    s_fadeFramesPerAlphaStep = framesPerAlphaStep;
    s_fadeCountdown = framesPerAlphaStep;
    s_fadeAlpha = IsScreenFadeIn(mode) ? SCREEN_FADE_OPAQUE_ALPHA : SCREEN_FADE_TRANSPARENT_ALPHA;
    if (mode > SCREEN_FADE_WHITE_MODE_THRESHOLD) {
        g_fadeColor = RGBA_MAKE(
            SCREEN_FADE_WHITE_COMPONENT,
            SCREEN_FADE_WHITE_COMPONENT,
            SCREEN_FADE_WHITE_COMPONENT,
            s_fadeAlpha
        );
    } else {
        g_fadeColor = RGBA_MAKE(
            SCREEN_FADE_BLACK_COMPONENT,
            SCREEN_FADE_BLACK_COMPONENT,
            SCREEN_FADE_BLACK_COMPONENT,
            s_fadeAlpha
        );
    }
}

#define SetScreenFadeAlpha(value)                                                                  \
    do {                                                                                           \
        const D3DCOLOR color = g_fadeColor;                                                        \
        s_fadeAlpha = (value);                                                                     \
        g_fadeColor = RGBA_SETALPHA(color, (value));                                               \
    } while (0)

void StepScreenFade(void) {
    if (g_fadeMode == SCREEN_FADE_NONE) {
        return;
    }
    if (--s_fadeCountdown != 0) {
        return;
    }
    s_screenCovered = false;
    s_fadeCountdown = s_fadeFramesPerAlphaStep;
    if (IsScreenFadeIn(g_fadeMode)) {
        if (s_fadeAlpha <= SCREEN_FADE_TRANSPARENT_ALPHA) {
            g_fadeMode = SCREEN_FADE_NONE;
            return;
        }
        s_fadeAlpha -= SCREEN_FADE_ALPHA_STEP;
    } else {
        if (s_fadeAlpha >= SCREEN_FADE_OPAQUE_ALPHA) {
            g_fadeMode = SCREEN_FADE_NONE;
            s_screenCovered = true;
            SetScreenFadeAlpha(SCREEN_FADE_OPAQUE_ALPHA);
            if (g_renderMode == RENDER_MODE_VIEW && g_scenePicture.visible) {
                ClearScenePicture();
            }
            return;
        }
        s_fadeAlpha += SCREEN_FADE_ALPHA_STEP;
    }
    SetScreenFadeAlpha(s_fadeAlpha);
}

i16 GetScreenFade(void) {
    return g_fadeMode;
}

void FinishScreenFade(void) {
    while (g_fadeMode != SCREEN_FADE_NONE) {
        RenderFrame();
    }
    s_screenCovered = false;
    PollInput();
    ClearMouseClicks();
    SetMouseState(MOUSE_BUTTONS_NONE, 0, 0);
    ClearDisplaySurface(g_renderTarget, NULL);
}

void WaitFrames(i16 count) {
    i16 frame;

    GetTextPlane(TEXT_PLANE_RETAINED_SLOT)->visible = false;
    ResetRenderMode();
    for (frame = 0; frame <= count - 1; frame++) {
        PollInput();
        RenderFrame();
    }
}

static BOOL s_appActive;

#ifdef GITEN_COMPAT
static void PumpMessages(void) {
    MSG message;

    for (;;) {
        if (PeekMessage(&message, NULL, 0, 0, PM_REMOVE)) {
            if (message.message == WM_QUIT) {
                exit(EXIT_SUCCESS);
            }
            TranslateMessage(&message);
            DispatchMessage(&message);
        } else if (s_appActive) {
            return;
        } else {
            WaitMessage();
        }
    }
}
#endif

void RunFrame(void) {
#ifdef GITEN_COMPAT
    PumpMessages();
#endif
    PollInput();
    LatchMouseClicks();
    RenderFrame();
}

static b32 NoMoveCommand(i16 nextPhase) {
    return true;
}

BOOL RunMoveCommand(i16 command, i16 nextPhase) {
    if (g_screenLayers[SCREEN_LAYER_PANEL]->visible) {
        g_screenLayers[SCREEN_LAYER_PANEL]->visible = false;
        ClearPanelLayerSurface();
    }
    return s_moveCommands[command & 7](nextPhase);
}

void RedrawFieldView(void) {
    if (g_renderMode == RENDER_MODE_VIEW) {
        s_viewDirty = true;
        s_viewChanged = true;
        DrawFieldView();
    }
}

void OpenTreasureBox(TreasureBox* box) {
    s_viewDirty = true;
    s_viewChanged = true;
    g_boxOpening = true;
    g_openingBox = box;
}

void RequestObjectRedraw(i16 index, i16 x, i16 y) {
    if (g_renderMode == RENDER_MODE_VIEW) {
        s_viewDirty = true;
        s_viewChanged = true;
        if (g_hotspotObject == index && (g_hotspotCellX != x || g_hotspotCellY != y)) {
            g_selectedHotspot = HOTSPOT_NONE;
        }
        DrawFieldView();
    }
}

u16 RotateByDirection(u16 mask, i16 direction) {
    u16 bits;

    for (bits = (direction & 3) << 2; bits > 0; bits--) {
        if (mask & 1) {
            mask = (mask >> 1) | 0x8000;
        } else {
            mask >>= 1;
        }
    }
    return mask;
}

i16 HasPendingNonNavigationRightClick(void) {
    return s_pendingNonNavigationRightClick;
}

void ClearPendingNonNavigationRightClick(void) {
    s_pendingNonNavigationRightClick = false;
}

void HideTextPlane(i16 plane) {
    GetTextPlane(plane)->visible = false;
}

static u32 s_joystickBits;

static u32 s_lastJoystickBits;

static u32 s_joystickPressed;

void PollJoystick(void) {
    JoystickState state;

    s_lastJoystickBits = s_joystickBits;
    s_joystickBits = ReadJoystick(&state);
    s_joystickPressed = (s_lastJoystickBits ^ 0xffff) & s_joystickBits;
}

static b32 s_directXReady;

void ReleaseGraphics(void) {
    i32 i;
    i32 j;

    FreeAutomap();
    for (i = 0; i < TEXT_PLANE_COUNT; i++) {
        FreeTextPlane(i);
    }
    for (i = 0; i < SPRITE_GROUP_COUNT; i++) {
        for (j = 0; j < SPRITE_FRAME_COUNT; j++) {
            ReleaseComObject(GetSpriteFramePicture(i, j)->surface);
        }
    }
    FreeMesh(&g_roomMesh);
    FreeMesh(&g_wallMesh);
    FreeMesh(&g_doorMesh);
    ReleaseTexture(&g_textBoxTexture);
    ReleaseTexture(&g_roomTexture);
    ReleaseTexture(&g_npcTexture);
    ReleaseTexture(&g_stairsUpTexture);
    ReleaseTexture(&g_stairsDownTexture);
    ReleaseTexture(&g_darkWallTexture);
    for (i = 0; i < FIELD_LAYER_COUNT; i++) {
        for (j = 0; j < ENEMY_TEXTURE_FRAMES; j++) {
            ReleaseTexture(&g_enemyTextures[i][j]);
        }
    }
    ReleaseComObject(g_viewCachePicture.surface);
    ReleaseComObject(g_targetPicture.surface);
    ReleaseComObject(g_fightBannerPicture.surface);
    ReleaseComObject(g_titleMenuPicture.surface);
    ReleaseComObject(g_statusPortraitPicture.surface);
    ReleaseComObject(g_commandBarPicture.surface);
    ReleaseComObject(g_statusPicture.surface);
    ReleaseComObject(g_leftFieldMessagePicture.surface);
    ReleaseComObject(g_centerFieldMessagePicture.surface);
    ReleaseComObject(g_rightFieldMessagePicture.surface);
    ReleaseComObject(g_mapMarkerPicture.surface);
    ReleaseComObject(g_iconStagingPicture.surface);
    ReleaseComObject(g_backdropPicture.surface);
    ReleaseComObject(g_effectFramePicture.surface);
    ReleaseComObject(g_whitePicture.surface);
    ReleaseComObject(g_cursorPicture.surface);
    ReleaseComObject(g_busyCursorPicture.surface);
    ReleaseComObject(g_spritePicture.surface);
    for (i = 0; i < ENEMY_PICTURE_COUNT; i++) {
        ReleaseComObject(g_enemyPictures[i].surface);
    }
    ReleaseComObject(g_scenePicture.surface);
    FreeScreenLayers();
    FreeGlyphSurface();
    ReleaseDirectInput();
    ReleaseComObject(g_shortSoundBuffer);
    ReleaseComObject(g_longSoundBuffer);
    ReleaseComObject(g_directSound);
    if (g_midiStream != NULL) {
        g_midiStream->Stop();
        delete g_midiStream;
        g_midiStream = NULL;
    }
    ReleaseComObject(g_screenViewport);
    ReleaseComObject(g_screenDevice);
    ReleaseComObject(g_viewport);
    ReleaseComObject(g_d3dDevice);
    ReleaseComObject(g_d3d);
    ReleaseComObject(g_zBuffer);
    ReleaseComObject(g_roomObject);
    ReleaseComObject(g_renderTarget);
    ReleaseComObject(g_primarySurface);
    ReleaseComObject(g_ddraw2);
    ReleaseComObject(g_ddraw);
    s_directXReady = false;
}

b32 InitDirectX(void) {
    ReleaseGraphics();
    if (!InitDirectDraw()) {
        return false;
    }
    if (!InitDirect3D()) {
        return false;
    }
    ClearScreenSurfaces();
    InitDirectInput();
    InitJoystick();
    g_soundEnabled = InitDirectSound();
    s_directXReady = true;
    return true;
}

#define CAMERA_SLIDE_UNITS_PER_FRAME 40.0f
#define CAMERA_SLIDE_CELL_UNITS 320.0f
#define CAMERA_SLIDE_REBASE_UNITS -320.0f

static b32 SlideForwardStep(D3DVALUE* progress) {
    D3DVALUE step = CAMERA_SLIDE_UNITS_PER_FRAME;
    b32 done = false;

    *progress += CAMERA_SLIDE_UNITS_PER_FRAME;
    if (*progress > CAMERA_SLIDE_CELL_UNITS) {
        step = CAMERA_SLIDE_REBASE_UNITS;
        done = true;
        CommitPartyStep();
        BuildRoomGeometry();
    }
    switch (g_viewDirection) {
        case VIEW_NORTH:
            g_cameraFrom.z += step;
            g_cameraAt.z += step;
            break;
        case VIEW_EAST:
            g_cameraFrom.x += step;
            g_cameraAt.x += step;
            break;
        case VIEW_SOUTH:
            g_cameraFrom.z -= step;
            g_cameraAt.z -= step;
            break;
        case VIEW_WEST:
            g_cameraFrom.x -= step;
            g_cameraAt.x -= step;
            break;
    }
    return done;
}

static b32 SlideBackStep(D3DVALUE* progress) {
    D3DVALUE step = CAMERA_SLIDE_UNITS_PER_FRAME;
    b32 done = false;

    *progress += CAMERA_SLIDE_UNITS_PER_FRAME;
    if (*progress > CAMERA_SLIDE_CELL_UNITS) {
        step = CAMERA_SLIDE_REBASE_UNITS;
        done = true;
        CommitPartyStep();
        BuildRoomGeometry();
    }
    switch (g_viewDirection) {
        case VIEW_NORTH:
            g_cameraFrom.z -= step;
            g_cameraAt.z -= step;
            break;
        case VIEW_EAST:
            g_cameraFrom.x -= step;
            g_cameraAt.x -= step;
            break;
        case VIEW_SOUTH:
            g_cameraFrom.z += step;
            g_cameraAt.z += step;
            break;
        case VIEW_WEST:
            g_cameraFrom.x += step;
            g_cameraAt.x += step;
            break;
    }
    return done;
}

static b32 SlideLeftStep(D3DVALUE* progress) {
    D3DVALUE step = CAMERA_SLIDE_UNITS_PER_FRAME;
    b32 done = false;

    *progress += CAMERA_SLIDE_UNITS_PER_FRAME;
    if (*progress > CAMERA_SLIDE_CELL_UNITS) {
        step = CAMERA_SLIDE_REBASE_UNITS;
        done = true;
        CommitPartyStep();
        BuildRoomGeometry();
    }
    switch (g_viewDirection) {
        case VIEW_NORTH:
            g_cameraFrom.x -= step;
            g_cameraAt.x -= step;
            break;
        case VIEW_EAST:
            g_cameraFrom.z += step;
            g_cameraAt.z += step;
            break;
        case VIEW_SOUTH:
            g_cameraFrom.x += step;
            g_cameraAt.x += step;
            break;
        case VIEW_WEST:
            g_cameraFrom.z -= step;
            g_cameraAt.z -= step;
            break;
    }
    return done;
}

static b32 SlideRightStep(D3DVALUE* progress) {
    D3DVALUE step = CAMERA_SLIDE_UNITS_PER_FRAME;
    b32 done = false;

    *progress += CAMERA_SLIDE_UNITS_PER_FRAME;
    if (*progress > CAMERA_SLIDE_CELL_UNITS) {
        step = CAMERA_SLIDE_REBASE_UNITS;
        done = true;
        CommitPartyStep();
        BuildRoomGeometry();
    }
    switch (g_viewDirection) {
        case VIEW_NORTH:
            g_cameraFrom.x += step;
            g_cameraAt.x += step;
            break;
        case VIEW_EAST:
            g_cameraFrom.z -= step;
            g_cameraAt.z -= step;
            break;
        case VIEW_SOUTH:
            g_cameraFrom.x -= step;
            g_cameraAt.x -= step;
            break;
        case VIEW_WEST:
            g_cameraFrom.z += step;
            g_cameraAt.z += step;
            break;
    }
    return done;
}

#define TURN_STEPS 30
#define TURN_SPEED 3.0f
#define TURN_END 30.0f
#define CAMERA_DISTANCE 160.0f

static b32 TurnLeftStep(D3DVALUE* progress) {
    D3DVALUE dx;
    D3DVALUE dz;
    i32 step;

    *progress += TURN_SPEED;
    step = static_cast<i32>(*progress);
    switch (g_viewDirection) {
        case VIEW_NORTH:
            dx = s_turnSine[step];
            dz = -s_turnSine[TURN_STEPS - step];
            break;
        case VIEW_EAST:
            dx = -s_turnSine[TURN_STEPS - step];
            dz = -s_turnSine[step];
            break;
        case VIEW_SOUTH:
            dx = -s_turnSine[step];
            dz = s_turnSine[TURN_STEPS - step];
            break;
        case VIEW_WEST:
            dx = s_turnSine[TURN_STEPS - step];
            dz = s_turnSine[step];
            break;
    }
    g_billboardX = dz;
    g_billboardZ = -dx;
    g_turnStep = step;
    g_cameraFrom.x = dx * CAMERA_DISTANCE;
    g_cameraFrom.z = dz * CAMERA_DISTANCE;
    if (*progress == TURN_END) {
        g_viewDirection = static_cast<i32>((g_viewDirection - 1) & 3);
        SetPartyDirection(g_viewDirection);
        BlitImage(
            g_screenLayers[SCREEN_LAYER_NAVIGATION]->surface,
            g_compassImages[g_viewDirection],
            32,
            32
        );
        return true;
    }
    return false;
}

static b32 TurnRightStep(D3DVALUE* progress) {
    D3DVALUE dx;
    D3DVALUE dz;
    i32 step;

    *progress += TURN_SPEED;
    step = static_cast<i32>(*progress);
    switch (g_viewDirection) {
        case VIEW_NORTH:
            dx = -s_turnSine[step];
            dz = -s_turnSine[TURN_STEPS - step];
            break;
        case VIEW_EAST:
            dx = -s_turnSine[TURN_STEPS - step];
            dz = s_turnSine[step];
            break;
        case VIEW_SOUTH:
            dx = s_turnSine[step];
            dz = s_turnSine[TURN_STEPS - step];
            break;
        case VIEW_WEST:
            dx = s_turnSine[TURN_STEPS - step];
            dz = -s_turnSine[step];
            break;
    }
    g_billboardX = dz;
    g_billboardZ = -dx;
    g_turnStep = step;
    g_cameraFrom.x = dx * CAMERA_DISTANCE;
    g_cameraFrom.z = dz * CAMERA_DISTANCE;
    if (*progress == TURN_END) {
        g_viewDirection = static_cast<i32>((g_viewDirection + 1) & 3);
        SetPartyDirection(g_viewDirection);
        BlitImage(
            g_screenLayers[SCREEN_LAYER_NAVIGATION]->surface,
            g_compassImages[g_viewDirection],
            32,
            32
        );
        return true;
    }
    return false;
}

static b32 TurnAroundStep(D3DVALUE* progress) {
    D3DVALUE dx;
    D3DVALUE dz;
    i32 step;

    *progress += TURN_SPEED;
    step = static_cast<i32>(*progress);
    switch (g_viewDirection) {
        case VIEW_NORTH:
            dx = -s_turnSine[step];
            dz = -s_turnSine[TURN_STEPS - step];
            break;
        case VIEW_EAST:
            dx = -s_turnSine[TURN_STEPS - step];
            dz = s_turnSine[step];
            break;
        case VIEW_SOUTH:
            dx = s_turnSine[step];
            dz = s_turnSine[TURN_STEPS - step];
            break;
        case VIEW_WEST:
            dx = s_turnSine[TURN_STEPS - step];
            dz = -s_turnSine[step];
            break;
    }
    g_billboardX = dz;
    g_billboardZ = -dx;
    g_turnStep = step;
    g_cameraFrom.x = dx * CAMERA_DISTANCE;
    g_cameraFrom.z = dz * CAMERA_DISTANCE;
    if (*progress == TURN_END) {
        g_viewDirection = static_cast<i32>((g_viewDirection + 1) & 3);
        if (s_halfTurned) {
            s_halfTurned = false;
            BlitImage(
                g_screenLayers[SCREEN_LAYER_NAVIGATION]->surface,
                g_compassImages[g_viewDirection],
                32,
                32
            );
            SetPartyDirection(g_viewDirection);
            return true;
        }
        *progress = 0.0f;
        s_halfTurned = true;
    }
    return false;
}

static b32 NoMoveStep(D3DVALUE* progress) {
    return true;
}

void PressPadButton(i32 button, BOOL pressed) {
    DrawPadButton(g_screenLayers[SCREEN_LAYER_NAVIGATION]->surface, button, pressed);
}

b32 AnimateMove(void) {
    b32 moving = false;

    if (g_moveState & MOVE_STATE_KIND) {
        if (s_lastMoveState != g_moveState) {
            s_moveProgress = 0.0f;
        }
        if (s_moveSteps[g_moveState & MOVE_STATE_KIND](&s_moveProgress)) {
            PressPadButton(s_movePadButtons[g_moveState & 7], false);
            DrawFieldView();
            g_moveState = MOVE_STATE_NONE;
            s_doorOpening = false;
            g_selectedHotspot = HOTSPOT_NONE;
            MapPosition* position = GetMapPosition();
            reinterpret_cast<void (*)(i32, i32, i32)>(RedrawFieldAt)(
                position->x,
                position->y,
                position->direction
            );
        }
        SetViewMatrix(g_viewMatrix, g_cameraFrom, g_cameraAt);
        g_d3dDevice->SetTransform(D3DTRANSFORMSTATE_VIEW, &g_viewMatrix);
        moving = true;
    }
    s_lastMoveState = g_moveState;
    return moving;
}

#define SHADE_NEAR 1120.0

void ShadeMesh(Mesh* mesh) {
    D3DVALUE w;
    D3DVECTOR view;
    u32 i;
    D3DVALUE shade;

    if (g_deviceType == D3D_DEVICE_RAMP) {
        for (i = 0; i < mesh->vertexCount; i++) {
            mesh->vertices[i].color = 0xffffffff;
        }
        return;
    }
    if (g_fixedLighting) {
        for (i = 0; i < mesh->vertexCount; i++) {
            mesh->vertices[i].color = 0xffffffff;
        }
        return;
    }
    for (i = 0; i < mesh->vertexCount; i++) {
        w = g_viewMatrix(0, 3) * mesh->vertices[i].sx + g_viewMatrix(1, 3) * mesh->vertices[i].sy
            + g_viewMatrix(2, 3) * mesh->vertices[i].sz + g_viewMatrix(3, 3);
        view.z =
            (g_viewMatrix(0, 2) * mesh->vertices[i].sx + g_viewMatrix(1, 2) * mesh->vertices[i].sy
             + g_viewMatrix(2, 2) * mesh->vertices[i].sz + g_viewMatrix(3, 2))
            / w;
        if (view.z <= SHADE_NEAR) {
            shade = 1.0f;
        } else {
            shade = (320.0f - view.z * 0.125f) / (view.z - 640.0);
        }
        mesh->vertices[i].color = D3DRGB(shade, shade, shade);
    }
}

i32 AnimateDoor(Mesh* mesh) {
    i32 result;
    i32 direction;
    i32 i;
    D3DVALUE swap;

    result = g_moveState;
    switch (g_moveState) {
        case MOVE_STATE_DOOR_AHEAD:
        case MOVE_STATE_DOOR_BACK:
            direction = g_viewDirection;
            break;
        case MOVE_STATE_DOOR_LEFT:
            direction = (g_viewDirection - 1) & 3;
            break;
        default:
            direction = (g_viewDirection + 1) & 3;
            break;
    }
    if (s_doorFrame == 0) {
        s_doorFrame = 16;
        for (i = 0; i < 4; i++) {
            mesh->vertices[i].sx = s_doorCorners[direction][i][0] * 160;
            mesh->vertices[i].sz = s_doorCorners[direction][i][1] * 160;
            mesh->vertices[i + 20].sx = s_doorCorners[direction][i][0] * 158;
            mesh->vertices[i + 20].sz = s_doorCorners[direction][i][1] * 158;
            mesh->vertices[i + 24].sx = s_doorCorners[direction][i][0] * 160;
            mesh->vertices[i + 24].sz = s_doorCorners[direction][i][1] * 160;
            mesh->vertices[i + 44].sx = s_doorCorners[direction][i][0] * 162;
            mesh->vertices[i + 44].sz = s_doorCorners[direction][i][1] * 162;
        }
        mesh->vertices[4].sx = mesh->vertices[7].sx = mesh->vertices[12].sx =
            mesh->vertices[15].sx = mesh->vertices[0].sx - s_doorCorners[direction][0][0];
        mesh->vertices[4].sz = mesh->vertices[7].sz = mesh->vertices[12].sz =
            mesh->vertices[15].sz = mesh->vertices[0].sz - s_doorCorners[direction][0][1];
        mesh->vertices[9].sx = mesh->vertices[10].sx = mesh->vertices[17].sx =
            mesh->vertices[18].sx = mesh->vertices[1].sx - s_doorCorners[direction][1][0];
        mesh->vertices[9].sz = mesh->vertices[10].sz = mesh->vertices[17].sz =
            mesh->vertices[18].sz = mesh->vertices[1].sz - s_doorCorners[direction][1][1];
        mesh->vertices[28].sx = mesh->vertices[31].sx = mesh->vertices[36].sx =
            mesh->vertices[39].sx = mesh->vertices[24].sx + s_doorCorners[direction][0][0];
        mesh->vertices[28].sz = mesh->vertices[31].sz = mesh->vertices[36].sz =
            mesh->vertices[39].sz = mesh->vertices[24].sz + s_doorCorners[direction][0][1];
        mesh->vertices[33].sx = mesh->vertices[34].sx = mesh->vertices[41].sx =
            mesh->vertices[42].sx = mesh->vertices[25].sx + s_doorCorners[direction][1][0];
        mesh->vertices[33].sz = mesh->vertices[34].sz = mesh->vertices[41].sz =
            mesh->vertices[42].sz = mesh->vertices[25].sz + s_doorCorners[direction][1][1];
        if (direction & 1) {
            mesh->vertices[11].sz = 0.0f;
            mesh->vertices[8].sz = 0.0f;
            mesh->vertices[6].sz = 0.0f;
            mesh->vertices[5].sz = 0.0f;
            mesh->vertices[35].sz = 0.0f;
            mesh->vertices[32].sz = 0.0f;
            mesh->vertices[30].sz = 0.0f;
            mesh->vertices[29].sz = 0.0f;
            mesh->vertices[13].sz = mesh->vertices[14].sz =
                s_doorWidths[0] * s_doorCorners[direction][0][1];
            mesh->vertices[16].sz = mesh->vertices[19].sz =
                s_doorWidths[0] * s_doorCorners[direction][1][1];
            mesh->vertices[37].sz = mesh->vertices[38].sz =
                s_doorWidths[0] * s_doorCorners[direction][0][1];
            mesh->vertices[40].sz = mesh->vertices[43].sz =
                s_doorWidths[0] * s_doorCorners[direction][1][1];
            mesh->vertices[5].sx = mesh->vertices[6].sx = mesh->vertices[8].sx =
                mesh->vertices[11].sx = mesh->vertices[13].sx = mesh->vertices[14].sx =
                    mesh->vertices[16].sx = mesh->vertices[19].sx =
                        s_doorCorners[direction][0][0] * 158;
            mesh->vertices[29].sx = mesh->vertices[30].sx = mesh->vertices[32].sx =
                mesh->vertices[35].sx = mesh->vertices[37].sx = mesh->vertices[38].sx =
                    mesh->vertices[40].sx = mesh->vertices[43].sx =
                        s_doorCorners[direction][0][0] * 162;
        } else {
            mesh->vertices[11].sx = 0.0f;
            mesh->vertices[8].sx = 0.0f;
            mesh->vertices[6].sx = 0.0f;
            mesh->vertices[5].sx = 0.0f;
            mesh->vertices[35].sx = 0.0f;
            mesh->vertices[32].sx = 0.0f;
            mesh->vertices[30].sx = 0.0f;
            mesh->vertices[29].sx = 0.0f;
            mesh->vertices[13].sx = mesh->vertices[14].sx =
                s_doorWidths[0] * s_doorCorners[direction][0][0];
            mesh->vertices[16].sx = mesh->vertices[19].sx =
                s_doorWidths[0] * s_doorCorners[direction][1][0];
            mesh->vertices[37].sx = mesh->vertices[38].sx =
                s_doorWidths[0] * s_doorCorners[direction][0][0];
            mesh->vertices[40].sx = mesh->vertices[43].sx =
                s_doorWidths[0] * s_doorCorners[direction][1][0];
            mesh->vertices[5].sz = mesh->vertices[6].sz = mesh->vertices[8].sz =
                mesh->vertices[11].sz = mesh->vertices[13].sz = mesh->vertices[14].sz =
                    mesh->vertices[16].sz = mesh->vertices[19].sz =
                        s_doorCorners[direction][0][1] * 158;
            mesh->vertices[29].sz = mesh->vertices[30].sz = mesh->vertices[32].sz =
                mesh->vertices[35].sz = mesh->vertices[37].sz = mesh->vertices[38].sz =
                    mesh->vertices[40].sz = mesh->vertices[43].sz =
                        s_doorCorners[direction][0][1] * 162;
        }
        mesh->vertices[4].tu = mesh->vertices[7].tu = 0.01f;
        mesh->vertices[10].tu = 0.49f;
        mesh->vertices[9].tu = 0.49f;
        mesh->vertices[31].tu = 0.01f;
        mesh->vertices[28].tu = 0.01f;
        mesh->vertices[34].tu = 0.49f;
        mesh->vertices[33].tu = 0.49f;
    } else {
        s_doorFrame--;
        mesh->vertices[4].tu = mesh->vertices[7].tu = s_doorEdgeU[s_doorFrame];
        mesh->vertices[9].tu = mesh->vertices[10].tu = 0.49f - s_doorEdgeU[s_doorFrame];
        mesh->vertices[28].tu = mesh->vertices[31].tu = s_doorEdgeU[s_doorFrame];
        mesh->vertices[33].tu = mesh->vertices[34].tu = 0.49f - s_doorEdgeU[s_doorFrame];
        if (direction & 1) {
            mesh->vertices[5].sz = mesh->vertices[6].sz =
                (s_doorWidths[s_doorFrame] - 2) * s_doorCorners[direction][0][1];
            mesh->vertices[8].sz = mesh->vertices[11].sz =
                (s_doorWidths[s_doorFrame] - 2) * s_doorCorners[direction][1][1];
            mesh->vertices[29].sz = mesh->vertices[30].sz =
                (s_doorWidths[s_doorFrame] + 2) * s_doorCorners[direction][0][1];
            mesh->vertices[32].sz = mesh->vertices[35].sz =
                (s_doorWidths[s_doorFrame] + 2) * s_doorCorners[direction][1][1];
        } else {
            mesh->vertices[5].sx = mesh->vertices[6].sx =
                (s_doorWidths[s_doorFrame] - 2) * s_doorCorners[direction][0][0];
            mesh->vertices[8].sx = mesh->vertices[11].sx =
                (s_doorWidths[s_doorFrame] - 2) * s_doorCorners[direction][1][0];
            mesh->vertices[29].sx = mesh->vertices[30].sx =
                (s_doorWidths[s_doorFrame] + 2) * s_doorCorners[direction][0][0];
            mesh->vertices[32].sx = mesh->vertices[35].sx =
                (s_doorWidths[s_doorFrame] + 2) * s_doorCorners[direction][1][0];
        }
        if (s_doorFrame == 0) {
            switch (g_moveState) {
                case MOVE_STATE_DOOR_AHEAD:
                    result = 1;
                    break;
                case MOVE_STATE_DOOR_BACK:
                    result = 2;
                    break;
                default:
                    result = (g_moveState != MOVE_STATE_DOOR_LEFT) + 3;
                    break;
            }
            FinishDoorStep();
        }
    }
    for (i = 24; i < 48; i += 2) {
        swap = mesh->vertices[i].sx;
        mesh->vertices[i].sx = mesh->vertices[i + 1].sx;
        mesh->vertices[i + 1].sx = swap;
        swap = mesh->vertices[i].sz;
        mesh->vertices[i].sz = mesh->vertices[i + 1].sz;
        mesh->vertices[i + 1].sz = swap;
    }
    g_d3dDevice->DrawIndexedPrimitive(
        D3DPT_TRIANGLELIST,
        D3DVT_LVERTEX,
        g_doorMesh.vertices,
        g_doorMesh.vertexCount,
        g_doorMesh.indices,
        g_doorMesh.indexCount,
        D3DDP_DONOTUPDATEEXTENTS
    );
    return result;
}

void DrawDragOutline(void) {
    static D3DTLVERTEX s_outline[5] = {
        D3DTLVERTEX(D3DVECTOR(0.0f, 0.0f, 0.0f), 1.0f, 0xffffffff, 0, 0.0f, 0.0f),
        D3DTLVERTEX(D3DVECTOR(0.0f, 0.0f, 0.0f), 1.0f, 0xffffffff, 0, 0.0f, 0.0f),
        D3DTLVERTEX(D3DVECTOR(0.0f, 0.0f, 0.0f), 1.0f, 0xffffffff, 0, 0.0f, 0.0f),
        D3DTLVERTEX(D3DVECTOR(0.0f, 0.0f, 0.0f), 1.0f, 0xffffffff, 0, 0.0f, 0.0f),
        D3DTLVERTEX(D3DVECTOR(0.0f, 0.0f, 0.0f), 1.0f, 0xffffffff, 0, 0.0f, 0.0f),
    };

    s_outline[0].sx = s_outline[3].sx = s_outline[4].sx = D3DVAL(g_dragRect.left);
    s_outline[0].sy = s_outline[1].sy = s_outline[4].sy = D3DVAL(g_dragRect.top);
    s_outline[1].sx = s_outline[2].sx = D3DVAL(g_dragRect.right);
    s_outline[2].sy = s_outline[3].sy = D3DVAL(g_dragRect.bottom);
    g_screenDevice->BeginScene();
    g_screenDevice
        ->DrawPrimitive(D3DPT_LINESTRIP, D3DVT_TLVERTEX, s_outline, 5, D3DDP_DONOTUPDATEEXTENTS);
    g_screenDevice->EndScene();
}

void DrawScreenFade(void) {
    static D3DTLVERTEX s_quad[4] = {
        D3DTLVERTEX(D3DVECTOR(0.0f, 0.0f, 0.0f), 1.0f, 0, 0, 0.0f, 0.0f),
        D3DTLVERTEX(D3DVECTOR(640.0f, 0.0f, 0.0f), 1.0f, 0, 0, 0.0f, 0.0f),
        D3DTLVERTEX(D3DVECTOR(640.0f, 480.0f, 0.0f), 1.0f, 0, 0, 0.0f, 0.0f),
        D3DTLVERTEX(D3DVECTOR(0.0f, 480.0f, 0.0f), 1.0f, 0, 0, 0.0f, 0.0f),
    };
    int i;

    for (i = 0; i < 4; i++) {
        s_quad[i].color = g_fadeColor;
    }
    if (g_screenDevice == NULL) {
        g_d3dDevice->BeginScene();
        g_d3dDevice->SetRenderState(D3DRENDERSTATE_TEXTUREHANDLE, 0);
        g_d3dDevice->SetRenderState(D3DRENDERSTATE_ZENABLE, false);
        g_d3dDevice->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, false);
        DrawScreenQuad(g_d3dDevice, s_quad);
        g_d3dDevice->SetRenderState(D3DRENDERSTATE_ZENABLE, true);
        g_d3dDevice->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, true);
        g_d3dDevice->EndScene();
    } else {
        g_screenDevice->BeginScene();
        DrawScreenQuad(g_screenDevice, s_quad);
        g_screenDevice->EndScene();
    }
}

void RenderTBox(void) {
    static D3DLVERTEX s_box[4] = {
        D3DLVERTEX(D3DVECTOR(0.0f, 80.0f, 0.0f), 0xffffffff, 0xff000000, 0.0f, 0.0f),
        D3DLVERTEX(D3DVECTOR(0.0f, 80.0f, 0.0f), 0xffffffff, 0xff000000, 0.0f, 0.0f),
        D3DLVERTEX(D3DVECTOR(0.0f, 0.0f, 0.0f), 0xffffffff, 0xff000000, 0.0f, 0.0f),
        D3DLVERTEX(D3DVECTOR(0.0f, 0.0f, 0.0f), 0xffffffff, 0xff000000, 0.0f, 0.0f),
    };
    TreasureBox* box;
    const MapPosition* position;
    i16 partyX;
    i16 partyY;
    BOOL textureSet;
    BOOL facing;
    i16 cellX;
    i16 cellY;
    int frame;
    i16 dx;
    i16 dz;
    int i;
    double distance;
    D3DVALUE light;
    HRESULT result;

    box = GetMapTreasureBoxes();
    if (box == NULL) {
        return;
    }
    position = GetMapPosition();
    partyX = position->x;
    partyY = position->y;
    textureSet = false;
    for (; box->head.x != TREASURE_BOX_END; box++) {
        facing = false;
        cellX = box->head.x;
        cellY = box->head.y;
        if (cellX < partyX - 3 || cellX > partyX + 3 || cellY < partyY - 3 || cellY > partyY + 3) {
            continue;
        }
        switch (g_viewDirection) {
            case VIEW_NORTH:
                if (cellX == partyX && cellY == partyY - 1) {
                    facing = true;
                }
                break;
            case VIEW_EAST:
                if (cellY == partyY && cellX == partyX + 1) {
                    facing = true;
                }
                break;
            case VIEW_SOUTH:
                if (cellX == partyX && cellY == partyY + 1) {
                    facing = true;
                }
                break;
            case VIEW_WEST:
                if (cellY == partyY && cellX == partyX - 1) {
                    facing = true;
                }
                break;
        }
        if (g_bilinearFiltering) {
            SetTextureFiltering(D3DFILTER_NEAREST);
        }
        if (!textureSet) {
            g_d3dDevice->SetRenderState(
                D3DRENDERSTATE_TEXTUREHANDLE,
                GetTextureHandle(&g_textBoxTexture)
            );
            textureSet = true;
        }
        frame = IsEventFlagSet(box->flagBank, box->flagIndex) != false;
        if (!frame && g_boxOpening && g_openingBox == box) {
            frame = 1;
        }
        if (box->head.code == CELL_TREASURE_BOX_LOWER_TEXTURE_HALF) {
            frame = (frame - 2) & 3;
        }
        dx = (cellX - partyX) * 320;
        dz = (partyY - cellY) * 320;
        switch (g_viewDirection) {
            case VIEW_NORTH:
                dz -= 40;
                break;
            case VIEW_EAST:
                dx -= 40;
                break;
            case VIEW_SOUTH:
                dz += 40;
                break;
            case VIEW_WEST:
                dx += 40;
                break;
        }
        s_box[0].x = g_billboardX * 40.0;
        s_box[3].x = g_billboardX * 40.0;
        s_box[1].x = -g_billboardX * 40.0;
        s_box[2].x = -g_billboardX * 40.0;
        s_box[0].z = g_billboardZ * 40.0;
        s_box[3].z = g_billboardZ * 40.0;
        s_box[1].z = -g_billboardZ * 40.0;
        s_box[2].z = -g_billboardZ * 40.0;
        for (i = 0; i < 4; i++) {
            s_box[i].x += dx;
            s_box[i].z += dz;
            s_box[i].tu = s_boxUV[frame][i][0];
            s_box[i].tv = s_boxUV[frame][i][1];
        }
        if (g_deviceType != D3D_DEVICE_RAMP) {
            if (!g_fixedLighting) {
                MakeBillboardCameraRelative(dx, dz);
                distance = GetBillboardDistance(dx, dz);
                SetDistanceLight(light, distance);
                SetQuadColor(s_box, D3DRGB(light, light, light));
            }
        }
        if (g_deviceType == D3D_DEVICE_RAMP) {
            result = g_d3dDevice->SetLightState(
                D3DLIGHTSTATE_MATERIAL,
                GetTextureMaterialHandle(&g_textBoxTexture, TEXTURE_SHADE_NORMAL)
            );
            if (result != D3D_OK) {
                TraceD3DCallError("lpD3DDev->SetLightState()@RenderTBox() returns ", result);
            }
        }
        DrawLitQuad(s_box);
        if (g_bilinearFiltering) {
            SetTextureFiltering(D3DFILTER_LINEAR);
        }
        if (IsCellInViewCone(partyX, partyY, box->head.x, box->head.y) && facing) {
            if (g_hotspotCount >= 64) {
                return;
            }
            Hotspot* hotspot = GetHotspot(g_hotspotCount);
            D3DVECTOR corner;
            D3DVECTOR screen;
            ProjectBillboardRect(hotspot->rect, s_box, corner, screen);
            hotspot->kind = HOTSPOT_BOX;
            hotspot->texture = &g_textBoxTexture;
            hotspot->data = box;
            g_hotspotCount++;
        }
    }
    g_boxOpening = false;
}

void RenderNPC(BOOL ownCellOnly) {
    static D3DLVERTEX s_npc[4] = {
        D3DLVERTEX(D3DVECTOR(0.0f, 256.0f, 0.0f), 0xffffffff, 0xff000000, 0.0f, 0.0f),
        D3DLVERTEX(D3DVECTOR(0.0f, 256.0f, 0.0f), 0xffffffff, 0xff000000, 1.0f, 0.0f),
        D3DLVERTEX(D3DVECTOR(0.0f, 0.0f, 0.0f), 0xffffffff, 0xff000000, 1.0f, 1.0f),
        D3DLVERTEX(D3DVECTOR(0.0f, 0.0f, 0.0f), 0xffffffff, 0xff000000, 0.0f, 1.0f),
    };
    const MapPosition* position;
    i16 partyX;
    i16 partyY;
    i16 count;
    i16 npc;
    u32 kind;
    const i16* cell;
    i16 cellX;
    i16 cellY;
    i32 offsetX;
    i32 offsetZ;
    i16 dx;
    i16 dz;
    double distance;
    D3DVALUE light;
    i16 textureSlot;
    Texture* texture;
    D3DVALUE bottomMargin;
    HRESULT result;
    u16 i;

    position = GetMapPosition();
    partyX = position->x;
    partyY = position->y;
    count = GetAreaNpcCount();
    for (npc = 0; npc < count; npc++) {
        kind = HOTSPOT_NPC;
        if (IsAreaNpcGone(npc)) {
            continue;
        }
        cell = GetAreaNpcCell(npc);
        cellX = cell[0];
        cellY = cell[1];
        if (cellX < partyX - 3 || cellX > partyX + 3 || cellY < partyY - 3 || cellY > partyY + 3) {
            continue;
        }
        switch (g_viewDirection) {
            case VIEW_NORTH:
                if (cellX == partyX && cellY == partyY - 1) {
                    kind = HOTSPOT_NPC_AHEAD;
                }
                break;
            case VIEW_EAST:
                if (cellY == partyY && cellX == partyX + 1) {
                    kind = HOTSPOT_NPC_AHEAD;
                }
                break;
            case VIEW_SOUTH:
                if (cellX == partyX && cellY == partyY + 1) {
                    kind = HOTSPOT_NPC_AHEAD;
                }
                break;
            case VIEW_WEST:
                if (cellY == partyY && cellX == partyX - 1) {
                    kind = HOTSPOT_NPC_AHEAD;
                }
                break;
        }
        offsetX = 0;
        offsetZ = 0;
        if (cellX == partyX && cellY == partyY) {
            switch (g_viewDirection) {
                case VIEW_NORTH:
                    offsetZ = 1;
                    break;
                case VIEW_EAST:
                    offsetX = 1;
                    break;
                case VIEW_SOUTH:
                    offsetZ = -1;
                    break;
                case VIEW_WEST:
                    offsetX = -1;
                    break;
            }
            kind = HOTSPOT_NPC_HERE;
        } else if (ownCellOnly) {
            continue;
        }
        if (g_moveState == MOVE_STATE_STEP && kind == HOTSPOT_NPC_HERE) {
            continue;
        }
        dx = (cellX - partyX) * 320 + offsetX;
        dz = (partyY - cellY) * 320 + offsetZ;
        s_npc[1].x = -g_billboardX * 128.0;
        s_npc[1].z = -g_billboardZ * 128.0;
        s_npc[2].x = -g_billboardX * 128.0;
        s_npc[2].z = -g_billboardZ * 128.0;
        s_npc[0].x = g_billboardX * 128.0;
        s_npc[0].z = g_billboardZ * 128.0;
        s_npc[3].x = g_billboardX * 128.0;
        s_npc[3].z = g_billboardZ * 128.0;
        TranslateBillboard(s_npc, dx, dz);
        if (g_deviceType != D3D_DEVICE_RAMP && !g_fixedLighting) {
            MakeBillboardCameraRelative(dx, dz);
            distance = GetBillboardDistance(dx, dz);
            SetDistanceLight(light, distance);
            SetQuadColor(s_npc, D3DRGB(light, light, light));
        }
        textureSlot = GetAreaNpcTextureSlot(npc);
        SelectNpcBillboardTexture(texture, textureSlot);
        g_d3dDevice->SetRenderState(D3DRENDERSTATE_TEXTUREHANDLE, GetTextureHandle(texture));
        bottomMargin = GetTextureBottomMargin(texture);
        if (g_deviceType == D3D_DEVICE_RAMP) {
            result = g_d3dDevice->SetLightState(
                D3DLIGHTSTATE_MATERIAL,
                GetTextureMaterialHandle(texture, TEXTURE_SHADE_NORMAL)
            );
            if (result != D3D_OK) {
                TraceD3DCallError("lpD3DDev->SetLightState()@RenderNPC() returns ", result);
            }
        }
        s_npc[0].y = s_npc[1].y = 256.0f - bottomMargin;
        s_npc[2].y = s_npc[3].y = -bottomMargin;
        DrawLitQuad(s_npc);
        if (IsCellInViewCone(partyX, partyY, cell[0], cell[1]) && kind != 0) {
            if (g_hotspotCount >= 64) {
                continue;
            }
            Hotspot* hotspot = GetHotspot(g_hotspotCount);
            D3DVECTOR corner;
            D3DVECTOR screen;
            ProjectBillboardRect(hotspot->rect, s_npc, corner, screen);
            hotspot->kind = kind;
            SelectNpcBillboardTexture(hotspot->texture, textureSlot);
            hotspot->data = GetAreaNpc(npc);
            cell = GetAreaNpcCell(npc);
            hotspot->targetX = cell[0];
            hotspot->targetY = cell[1];
            g_hotspotCount++;
        }
    }
    if (g_hotspotCount > 1 && GetHotspot(g_hotspotCount - 1)->kind > 3
        && GetHotspot(g_hotspotCount - 2)->kind > 3
        && GetHotspot(g_hotspotCount - 1)->kind > GetHotspot(g_hotspotCount - 2)->kind) {
        Hotspot swap = *GetHotspot(g_hotspotCount - 1);

        *GetHotspot(g_hotspotCount - 1) = *GetHotspot(g_hotspotCount - 2);
        *GetHotspot(g_hotspotCount - 2) = swap;
    }
    for (i = 0; i < g_hotspotCount; i++) {
        if (GetHotspot(i)->kind > 3) {
            GetHotspot(i)->kind = HOTSPOT_NPC;
        }
    }
}

void RenderEnemy(BOOL shade, BOOL anyCell, BOOL byDistance) {
    static D3DLVERTEX s_enemy[4] = {
        D3DLVERTEX(D3DVECTOR(0.0f, 256.0f, 0.0f), 0xffffffff, 0xff000000, 0.0f, 0.0f),
        D3DLVERTEX(D3DVECTOR(0.0f, 256.0f, 0.0f), 0xffffffff, 0xff000000, 1.0f, 0.0f),
        D3DLVERTEX(D3DVECTOR(0.0f, 0.0f, 0.0f), 0xffffffff, 0xff000000, 1.0f, 1.0f),
        D3DLVERTEX(D3DVECTOR(0.0f, 0.0f, 0.0f), 0xffffffff, 0xff000000, 0.0f, 1.0f),
    };
    MapPosition* position;
    i16 partyX;
    i16 partyY;
    i16 x;
    i16 y;
    i16 i;
    i16 found;
    i16 n;
    i16 objects[16];
    i16 visible;
    i16 index;
    i16 imageCode;
    BOOL lit;
    i32 offsetX;
    i32 offsetZ;
    i32 spread;
    D3DVALUE lift;
    i16 dx;
    i16 dz;
    i32 vanishFrame;
    i32 width;
    i32 height;
    i16 layer;
    i32 level;
    double distance;
    D3DVALUE light;
    HRESULT result;
    RECT rect;
    MapCoord* coord;
    BITMAPINFOHEADER* info;

    if (GetObjectsFrozen()) {
        return;
    }
    CheckAllObjects();
    position = GetMapPosition();
    partyX = position->x;
    partyY = position->y;
    if (g_moveState == MOVE_STATE_NONE) {
        UpdateViewCells(partyX, partyY);
    }
    for (x = partyX - 3; x <= partyX + 3; x++) {
        for (y = partyY - 3; y <= partyY + 3; y++) {
            found = 0;
            for (i = 0; i < 16; i++) {
                if (GetObjectLifeStateAt(i) == 0) {
                    continue;
                }
                if (!anyCell) {
                    visible = IsCellInViewCone(partyX, partyY, x, y);
                    if (!visible) {
                        continue;
                    }
                }
                coord = GetObjectCoordPtr(i);
                if (x == coord->x && y == coord->y) {
                    objects[found++] = i;
                }
            }
            for (n = found - 1; n >= 0; n--) {
                index = objects[n];
                imageCode = GetObjectFacingImageCode(index);
                lit = IsFieldObjectImageLit(imageCode);
                if (lit) {
                    imageCode &= FIELD_OBJECT_IMAGE_INDEX_MASK;
                }
                if (g_moveState >= MOVE_STATE_TURN_FIRST && g_moveState <= MOVE_STATE_TURN_LAST
                    && g_turnStep > 15) {
                    if (g_moveState == MOVE_STATE_TURN_LEFT) {
                        imageCode = s_turnImageCodesLeft[imageCode + 1];
                    } else {
                        imageCode = s_turnImageCodesRight[imageCode + 1];
                    }
                }
                if (imageCode < 0) {
                    s_enemy[3].tu = 1.0f;
                    s_enemy[0].tu = 1.0f;
                    s_enemy[2].tu = 0.0f;
                    s_enemy[1].tu = 0.0f;
                    imageCode = -imageCode;
                } else {
                    s_enemy[3].tu = 0.0f;
                    s_enemy[0].tu = 0.0f;
                    s_enemy[2].tu = 1.0f;
                    s_enemy[1].tu = 1.0f;
                }
                offsetX = 0;
                offsetZ = 0;
                lift = 0.0f;
                if (x == partyX && y == partyY) {
                    if (g_renderMode == RENDER_MODE_VIEW_FRAME) {
                        switch (g_viewDirection) {
                            case VIEW_NORTH:
                                offsetZ = 30;
                                partyY++;
                                break;
                            case VIEW_EAST:
                                offsetX = -30;
                                partyX--;
                                break;
                            case VIEW_SOUTH:
                                offsetZ = -30;
                                partyY--;
                                break;
                            case VIEW_WEST:
                                offsetX = 30;
                                partyX++;
                                break;
                        }
                    } else {
                        lift = 30.0f;
                        switch (g_viewDirection) {
                            case VIEW_NORTH:
                                offsetZ = 40;
                                break;
                            case VIEW_EAST:
                                offsetX = 40;
                                break;
                            case VIEW_SOUTH:
                                offsetZ = -40;
                                break;
                            case VIEW_WEST:
                                offsetX = -40;
                                break;
                        }
                    }
                } else {
                    switch (g_viewDirection) {
                        case VIEW_NORTH:
                            offsetZ = -30;
                            break;
                        case VIEW_EAST:
                            offsetX = -30;
                            break;
                        case VIEW_SOUTH:
                            offsetZ = 30;
                            break;
                        case VIEW_WEST:
                            offsetX = 30;
                            break;
                    }
                }
                dx = (x - partyX) * 320 + offsetX;
                dz = (partyY - y) * 320 + offsetZ;
                spread = 0;
                if (found == CELL_PAIR) {
                    spread = 40;
                    if (n == 0) {
                        spread = -40;
                    }
                } else if (found > 2 && n % SPREAD_SLOTS != 0) {
                    spread = 40;
                    if (n % SPREAD_SLOTS == SPREAD_SLOT_LEFT) {
                        spread = -40;
                    }
                }
                switch (g_viewDirection) {
                    case VIEW_NORTH:
                        dx += spread;
                        break;
                    case VIEW_EAST:
                        dz -= spread;
                        break;
                    case VIEW_SOUTH:
                        dx -= spread;
                        break;
                    case VIEW_WEST:
                        dz += spread;
                        break;
                }
                if (lit) {
                    vanishFrame = GetObjectVanishFrame(index);
                    width = s_objectVanishSizes[vanishFrame - OBJECT_VANISH_FIRST_FRAME][0];
                    height = s_objectVanishSizes[vanishFrame - OBJECT_VANISH_FIRST_FRAME][1];
                    light = D3DVAL(vanishFrame) * 0.125f;
                    level = static_cast<int>(light * 255.0f);
                    SetQuadSpecular(s_enemy, RGBA_MAKE(level, level, level, 0xff));
                } else {
                    width = 128;
                    height = 256;
                    SetQuadSpecular(s_enemy, 0xff000000);
                }
                const double billboardWidth = width;
                const double farLeftX = -g_billboardX * billboardWidth;
                const double farRightX = g_billboardX * billboardWidth;
                const double farRightZ = g_billboardZ * billboardWidth;
                const double farLeftZ = -g_billboardZ * billboardWidth;
                s_enemy[3].x = farRightX;
                s_enemy[3].z = farRightZ;
                s_enemy[2].x = farLeftX;
                s_enemy[2].z = farLeftZ;
                s_enemy[1].x = s_enemy[2].x;
                s_enemy[0].x = s_enemy[3].x;
                s_enemy[0].z = s_enemy[3].z;
                s_enemy[1].z = s_enemy[2].z;
                layer = GetObjectLayer(index) & 1;
                s_enemy[2].y = s_enemy[3].y =
                    lift - GetTextureBottomMargin(&g_enemyTextures[layer][0]);
                s_enemy[1].y = s_enemy[2].y + height;
                s_enemy[0].y = s_enemy[1].y;
                TranslateBillboard(s_enemy, dx, dz);
                if (g_deviceType != D3D_DEVICE_RAMP && shade && !g_fixedLighting) {
                    MakeBillboardCameraRelative(dx, dz);
                    if (byDistance) {
                        distance = GetBillboardDistance(dx, dz);
                        SetDistanceLight(light, distance);
                    } else {
                        light = 1.0f;
                    }
                    level = static_cast<int>(light * 255.0f);
                    SetQuadColor(s_enemy, RGBA_MAKE(level, level, level, 0xff));
                } else {
                    SetQuadColor(s_enemy, 0xffffffff);
                }
                g_d3dDevice->SetRenderState(
                    D3DRENDERSTATE_TEXTUREHANDLE,
                    GetTextureHandle(&g_enemyTextures[layer][imageCode])
                );
                if (g_deviceType == D3D_DEVICE_RAMP) {
                    if (!lit) {
                        result = g_d3dDevice->SetLightState(
                            D3DLIGHTSTATE_MATERIAL,
                            GetTextureMaterialHandle(
                                &g_enemyTextures[layer][imageCode],
                                TEXTURE_SHADE_NORMAL
                            )
                        );
                    } else {
                        result = g_d3dDevice->SetLightState(
                            D3DLIGHTSTATE_MATERIAL,
                            GetTextureMaterialHandle(
                                &g_enemyTextures[layer][imageCode],
                                TEXTURE_SHADE_LIT
                            )
                        );
                    }
                    if (result != D3D_OK) {
                        TraceD3DCallError(
                            "lpD3DDev->SetLightState()@RenderEnemy() returns ",
                            result
                        );
                    }
                } else if (lit) {
                    g_d3dDevice->SetRenderState(D3DRENDERSTATE_SPECULARENABLE, true);
                }
                info = &g_enemyTextures[layer][imageCode].image->info;
                if (info->biWidth > 256) {
                    for (i = 0; i < 4; i++) {
                        s_enemy[i].x *= 2.0f;
                    }
                }
                if (info->biWidth > 256 && !HasTextureHandle(&g_enemyTextures[layer][imageCode])) {
                    if (!lit) {
                        rect.left = 128;
                        rect.top = 100;
                        rect.right = 512;
                        rect.bottom = 292;
                        g_renderTarget->Blt(
                            &rect,
                            g_enemyPictures[imageCode].surface,
                            &g_enemyPictures[imageCode].rect,
                            DDBLT_KEYSRC | DDBLT_WAIT,
                            NULL
                        );
                    } else {
                        rect.left = 256 - s_objectVanishSizes[vanishFrame][0];
                        rect.top = 214 - s_objectVanishSizes[vanishFrame][1] / 2;
                        rect.right = 640 - rect.left;
                        rect.bottom = s_objectVanishSizes[vanishFrame][1] / 2 + 178;
                        g_renderTarget->Blt(
                            &rect,
                            g_enemyPictures[ENEMY_PICTURE_LIT].surface,
                            &g_enemyPictures[ENEMY_PICTURE_LIT].rect,
                            DDBLT_KEYSRC | DDBLT_WAIT,
                            NULL
                        );
                    }
                } else {
                    DrawLitQuad(s_enemy);
                }
                if (lit) {
                    g_d3dDevice->SetRenderState(D3DRENDERSTATE_SPECULARENABLE, false);
                }
                if (visible) {
                    if (g_hotspotCount >= 64) {
                        break;
                    }
                    Hotspot* hotspot = GetHotspot(g_hotspotCount);
                    D3DVECTOR corner;
                    D3DVECTOR screen;
                    ProjectBillboardRect(hotspot->rect, s_enemy, corner, screen);
                    hotspot->kind = HOTSPOT_TARGET;
                    hotspot->texture = &g_enemyTextures[layer][imageCode];
                    hotspot->value = GetObjectSlot(index);
                    coord = GetObjectCoordPtr(index);
                    hotspot->targetX = coord->x;
                    hotspot->targetY = coord->y;
                    hotspot->data = NULL;
                    g_hotspotCount++;
                }
            }
        }
    }
}

Picture g_targetPicture;

static u32 s_markX;

static u32 s_markY;

void DrawHotspotMarks(void) {
    RECT source;
    i32 i;
    u8 anyTarget;
    u32 x;
    u32 y;

    if (g_selectedHotspot == HOTSPOT_NONE || s_markedCount != g_hotspotCount) {
        anyTarget = true;
        s_markedCount = g_hotspotCount;
        if (AnyObjectInReach()) {
            anyTarget = false;
        }
        for (i = g_hotspotCount - 1; i >= 0; i--) {
            if (GetHotspot(i)->kind == HOTSPOT_TARGET
                && GetPartyView(GetHotspot(i)->targetX, GetHotspot(i)->targetY)
                && (anyTarget || IsPartyAt(GetHotspot(i)->targetX, GetHotspot(i)->targetY))) {
                s_markedHotspot = HOTSPOT_NONE;
                g_selectedHotspot = i;
                break;
            }
        }
    }
    if (g_selectedHotspot == HOTSPOT_NONE) {
        return;
    }
    if (s_markedHotspot != g_selectedHotspot) {
        s_markedHotspot = g_selectedHotspot;
        s_markedCount = g_hotspotCount;
        s_markFrame = 0;
        s_markX =
            (GetHotspot(g_selectedHotspot)->rect.right - GetHotspot(g_selectedHotspot)->rect.left)
                / 2
            + GetHotspot(g_selectedHotspot)->rect.left;
        if (s_markX > MARK_RIGHT) {
            s_markX = MARK_RIGHT;
        } else if (s_markX < MARK_HALF) {
            s_markX = MARK_HALF;
        }
        if (IsPartyAt(
                GetHotspot(g_selectedHotspot)->targetX,
                GetHotspot(g_selectedHotspot)->targetY
            )) {
            s_markY = MARK_BOTTOM;
        } else {
            s_markY = (GetHotspot(g_selectedHotspot)->rect.bottom
                       - GetHotspot(g_selectedHotspot)->rect.top)
                          / 2
                      + GetHotspot(g_selectedHotspot)->rect.top;
            if (s_markY > MARK_BOTTOM) {
                s_markY = MARK_BOTTOM;
            } else if (s_markY < MARK_HALF) {
                s_markY = MARK_HALF;
            }
        }
        g_hotspotObject = GetHotspot(g_selectedHotspot)->value;
        g_hotspotCellX = GetHotspot(g_selectedHotspot)->targetX;
        g_hotspotCellY = GetHotspot(g_selectedHotspot)->targetY;
    }
    if (s_markFrame < MARK_STEPS) {
        source.top = 0;
        source.left = 0;
        source.bottom = MARK_HALF;
        source.right = MARK_HALF;
        g_renderTarget->BltFast(
            s_markX / MARK_STEPS * s_markFrame,
            s_markY / MARK_STEPS * s_markFrame,
            g_targetPicture.surface,
            &source,
            DDBLTFAST_SRCCOLORKEY
        );
        source.top = 0;
        source.left = MARK_HALF;
        source.right = MARK_SIZE;
        source.bottom = MARK_HALF;
        g_renderTarget->BltFast(
            MARK_RIGHT - (MARK_RIGHT - s_markX) / MARK_STEPS * s_markFrame,
            s_markY / MARK_STEPS * s_markFrame,
            g_targetPicture.surface,
            &source,
            DDBLTFAST_SRCCOLORKEY
        );
        source.top = MARK_HALF;
        source.left = MARK_HALF;
        source.bottom = MARK_SIZE;
        source.right = MARK_SIZE;
        g_renderTarget->BltFast(
            MARK_RIGHT - (MARK_RIGHT - s_markX) / MARK_STEPS * s_markFrame,
            MARK_BOTTOM - (MARK_BOTTOM - s_markY) / MARK_STEPS * s_markFrame,
            g_targetPicture.surface,
            &source,
            DDBLTFAST_SRCCOLORKEY
        );
        source.left = 0;
        source.top = MARK_HALF;
        source.right = MARK_HALF;
        source.bottom = MARK_SIZE;
        g_renderTarget->BltFast(
            s_markX / MARK_STEPS * s_markFrame,
            MARK_BOTTOM - (MARK_BOTTOM - s_markY) / MARK_STEPS * s_markFrame,
            g_targetPicture.surface,
            &source,
            DDBLTFAST_SRCCOLORKEY
        );
        s_markFrame++;
    } else {
        x = max(s_markX - MARK_HALF, 0);
        y = max(s_markY - MARK_HALF, 0);
        source.top = 0;
        source.left = 0;
        source.bottom = MARK_SIZE;
        source.right = MARK_SIZE;
        g_renderTarget->BltFast(x, y, g_targetPicture.surface, &source, DDBLTFAST_SRCCOLORKEY);
    }
}

void BlitFieldBackground(void) {
    i16 state = GetGameState();
    if (state == GAME_STATE_SHOT || state == GAME_STATE_CLOSING_EFFECT) {
        RECT source;
        source.top = 0;
        source.left = 0;
        source.right = SCREEN_WIDTH;
        source.bottom = VIEW_HEIGHT;
        g_renderTarget->BltFast(0, 0, g_backdropPicture.surface, &source, DDBLTFAST_SRCCOLORKEY);
    }
}

void DrawSceneOverlay(void) {
    if (GetGameState() == GAME_STATE_SCRIPT_ANIMATION) {
        BlitPicture(g_renderTarget, 0, 0, &g_backdropPicture, DDBLTFAST_SRCCOLORKEY);
    }
}

void DrawStairs(void) {
    static D3DLVERTEX s_stairs[4] = {
        D3DLVERTEX(D3DVECTOR(0.0f, 320.0f, 0.0f), 0xffffffff, 0xff000000, 0.0f, 0.0f),
        D3DLVERTEX(D3DVECTOR(0.0f, 320.0f, 0.0f), 0xffffffff, 0xff000000, 1.0f, 0.0f),
        D3DLVERTEX(D3DVECTOR(0.0f, 0.0f, 0.0f), 0xffffffff, 0xff000000, 1.0f, 1.0f),
        D3DLVERTEX(D3DVECTOR(0.0f, 0.0f, 0.0f), 0xffffffff, 0xff000000, 0.0f, 1.0f),
    };
    i32 dx = 0;
    i32 dy = 0;
    i32 depth = STAIRS_FAR;
    i32 x0;
    i32 x1;
    i32 z0;
    i32 z1;
    i16 code;
    Texture* texture;
    HRESULT result;

    switch (g_viewDirection) {
        case VIEW_NORTH:
            dy = -1;
            break;
        case VIEW_EAST:
            dx = 1;
            break;
        case VIEW_SOUTH:
            dy = 1;
            break;
        case VIEW_WEST:
            dx = -1;
            break;
    }
    code = GetCellAtOffset(dx, dy);
    if (code & CELL_STAIRS_NEAR) {
        code &= 0xff & ~CELL_STAIRS_NEAR;
        depth = STAIRS_HALF_WIDTH;
    }
    switch (g_viewDirection) {
        case VIEW_NORTH:
            x0 = -STAIRS_HALF_WIDTH;
            x1 = STAIRS_HALF_WIDTH;
            z1 = depth;
            z0 = depth;
            break;
        case VIEW_EAST:
            z0 = STAIRS_HALF_WIDTH;
            z1 = -STAIRS_HALF_WIDTH;
            x1 = depth;
            x0 = depth;
            break;
        case VIEW_SOUTH:
            x0 = STAIRS_HALF_WIDTH;
            x1 = -STAIRS_HALF_WIDTH;
            z1 = -depth;
            z0 = -depth;
            break;
        case VIEW_WEST:
            z0 = -STAIRS_HALF_WIDTH;
            z1 = STAIRS_HALF_WIDTH;
            x1 = -depth;
            x0 = -depth;
            break;
    }
    if (code == CELL_STAIRS_UP || code == CELL_STAIRS_DOWN || code == CELL_STEPS_UP
        || code == CELL_STEPS_DOWN) {
        s_stairs[0].x = s_stairs[3].x = static_cast<D3DVALUE>(x0);
        s_stairs[1].x = s_stairs[2].x = static_cast<D3DVALUE>(x1);
        s_stairs[0].z = s_stairs[3].z = static_cast<D3DVALUE>(z0);
        s_stairs[1].z = s_stairs[2].z = static_cast<D3DVALUE>(z1);
        texture = code & 1 ? &g_stairsDownTexture : &g_stairsUpTexture;
        g_d3dDevice->SetRenderState(D3DRENDERSTATE_TEXTUREHANDLE, GetTextureHandle(texture));
        if (g_deviceType == D3D_DEVICE_RAMP) {
            result = g_d3dDevice->SetLightState(
                D3DLIGHTSTATE_MATERIAL,
                GetTextureMaterialHandle(texture, TEXTURE_SHADE_NORMAL)
            );
            if (result != D3D_OK) {
                TraceD3DCallError("lpD3DDev->SetLightState()@DispStayer() returns ", result);
            }
        }
        DrawLitQuad(s_stairs);
    }
}

i32 DrawSprites(void) {
    i32 count = 0;
    i32 order;
    i16 slot;
    i16 group;
    i16 frame;
    RECT rect;
    RECT dest;
    u32 top;
    u32 image;
    if (s_screenSaved) {
        return 0;
    }
    for (order = 0; order < SPRITE_SLOT_COUNT; order++) {
        slot = g_spriteOrder[order];
        if (slot == SPRITE_UNPLACED) {
            continue;
        }
        frame = GetSpriteSlotFrame(GetSpriteSlot(slot));
        if (frame == SPRITE_UNPLACED) {
            continue;
        }
        group = GetSpriteSlotGroup(GetSpriteSlot(slot));
        if (IsSpriteFrameIndexOutOfRange(group, frame)) {
            continue;
        }
        if (GetSpriteFramePicture(group, frame)->surface == NULL) {
            continue;
        }
        rect = GetSpriteFramePicture(group, frame)->rect;
        count++;
        image = GetSpriteFramePicture(group, frame)->id;
        if (image == SPRITE_IMAGE_CACHED_BACKDROP || image == SPRITE_IMAGE_CACHED_OVERLAY) {
            if (g_spritePicture.id != image) {
                g_spritePicture.rect = GetSpriteFramePicture(group, frame)->rect;
                g_spritePicture.surface->BltFast(
                    0,
                    0,
                    GetSpriteFramePicture(group, frame)->surface,
                    &rect,
                    DDBLTFAST_WAIT
                );
                g_spritePicture.id = image;
            }
        } else if (image == SPRITE_IMAGE_CLEAR_BACKDROP && frame == 0) {
            if (g_spritePicture.id) {
                ClearDisplaySurface(g_spritePicture.surface, &rect);
                g_spritePicture.id = 0;
            }
        } else if (image < SPRITE_IMAGE_INSET_END && image > SPRITE_IMAGE_INSET_EXCLUSIVE_BEGIN) {
            BlitPicture(g_renderTarget, 0, 0, &g_spritePicture, DDBLTFAST_SRCCOLORKEY);
        }
        if (image < SPRITE_IMAGE_INSET_END && image > SPRITE_IMAGE_INSET_EXCLUSIVE_BEGIN) {
            if (g_spritePicture.id == SPRITE_IMAGE_CACHED_BACKDROP) {
                g_renderTarget->BltFast(
                    240,
                    176,
                    GetSpriteFramePicture(group, frame)->surface,
                    &rect,
                    DDBLTFAST_SRCCOLORKEY
                );
            }
        } else if (image == SPRITE_IMAGE_CLEAR_BACKDROP) {
            g_renderTarget->BltFast(
                0,
                0,
                GetSpriteFramePicture(group, frame)->surface,
                &rect,
                DDBLTFAST_WAIT | DDBLTFAST_SRCCOLORKEY
            );
            g_scenePicture.visible = false;
            BlitPicture(g_renderTarget, 204, 112, &g_spritePicture, DDBLTFAST_SRCCOLORKEY);
        } else if (image == SPRITE_IMAGE_CACHED_OVERLAY) {
            g_scenePicture.visible = false;
            g_renderTarget->BltFast(
                204,
                112,
                GetSpriteFramePicture(group, frame)->surface,
                &rect,
                DDBLTFAST_SRCCOLORKEY
            );
        } else {
            if (image != SPRITE_IMAGE_CACHED_BACKDROP) {
                g_scenePicture.visible = true;
                if (g_spritePicture.id) {
                    ClearDisplaySurface(g_spritePicture.surface, &rect);
                    g_spritePicture.id = 0;
                }
            }
            if (GetSpriteSlotY(GetSpriteSlot(slot)) != 0
                && GetPictureSurfaceWidth(GetSpriteFramePicture(group, frame)) != SCREEN_WIDTH) {
                top = GetSpriteSlotY(GetSpriteSlot(slot)) - rect.bottom / 2;
                if (top > 28) {
                    top -= 28;
                } else {
                    top = 0;
                }
            } else {
                top = 0;
            }
            if (GetPictureSurfaceWidth(GetSpriteFramePicture(group, frame)) != SCREEN_WIDTH) {
                i32 width = rect.right - rect.left;
                i32 height = rect.bottom - rect.top;
                dest.left = GetSpriteSlotX(GetSpriteSlot(slot)) - width * 3 / 8;
                dest.top = top + height / 8;
                dest.right = dest.left + width * 3 / 4;
                dest.bottom = top + height * 7 / 8;
                g_renderTarget->Blt(
                    &dest,
                    GetSpriteFramePicture(group, frame)->surface,
                    &rect,
                    DDBLT_KEYSRC,
                    NULL
                );
            } else {
                g_renderTarget->BltFast(
                    0,
                    top,
                    GetSpriteFramePicture(group, frame)->surface,
                    &rect,
                    DDBLTFAST_WAIT | DDBLTFAST_SRCCOLORKEY
                );
            }
        }
    }
    return count;
}

void DrawSceneSprites(void) {
    if (s_screenSaved) {
        return;
    }
    for (i32 i = SPRITE_SLOT_COUNT - 1; i >= 0; i--) {
        const SpriteSlot* slot = GetSpriteSlot(i);
        LPDIRECTDRAWSURFACE surface;
        RECT dest;
        RECT source;
        i32 x;
        i32 y;
        i32 lift;

        if (GetSpriteSlotFrame(slot) == SPRITE_UNPLACED) {
            continue;
        }
        if (IsSpriteFrameIndexOutOfRange(GetSpriteSlotGroup(slot), GetSpriteSlotFrame(slot))) {
            continue;
        }
        surface = GetSpriteSlotPicture(slot)->surface;
        if (surface == NULL) {
            continue;
        }
        dest = GetSpriteSlotPicture(slot)->rect;
        x = GetSpriteSlotX(slot) - dest.right / 2;
        y = GetSpriteSlotY(slot);
        lift = dest.bottom * 3 / 4;
        if (y > lift) {
            y -= lift;
        } else {
            y = 0;
        }
        dest.left += x;
        dest.right += x;
        dest.top += y;
        dest.bottom += y;
        source.left = 0;
        source.top = 0;
        source.right = GetPictureSurfaceWidth(GetSpriteSlotPicture(slot));
        source.bottom = GetPictureSurfaceHeight(GetSpriteSlotPicture(slot));
        g_renderTarget->Blt(&dest, surface, &source, DDBLT_KEYSRC, NULL);
    }
}

void BlitScreenLayers(i32 first, i32 last, u32 flags) {
    i32 i;
    i32 index;

    if (flags & BLIT_LAYERS_ORDERED) {
        for (i = first; i < last; i++) {
            index = s_layerOrder[i];
            BlitScreenLayer(g_renderTarget, g_screenLayers[index]);
        }
    } else {
        for (i = last - 1; i >= first; i--) {
            BlitScreenLayer(g_renderTarget, g_layerStack[i]);
        }
    }
}

i32 BlitTextPlanes(i32 first, i32 last, u32 skip) {
    RECT rows;
    i32 blitted = 0;
    i32 plane;

    for (plane = first; plane < last; plane++) {
        if (!(skip & (1 << plane)) && GetTextPlane(plane)->kind != TEXT_PLANE_FREE
            && GetTextPlane(plane)->visible) {
            g_renderTarget->BltFast(
                GetTextPlane(plane)->left,
                GetTextPlane(plane)->top,
                GetTextPlane(plane)->surface,
                &GetTextPlane(plane)->sourceRect,
                DDBLTFAST_SRCCOLORKEY | DDBLTFAST_WAIT
            );
            g_renderTarget->BltFast(
                GetTextPlane(plane)->left,
                GetTextPlane(plane)->top,
                GetTextPlane(plane)->glyphSurface,
                &GetTextPlane(plane)->sourceRect,
                DDBLTFAST_SRCCOLORKEY | DDBLTFAST_WAIT
            );
            blitted++;
            if (GetTextPlane(plane)->kind == TEXT_PLANE_KIND_KEYPAD
                && s_keypadHighlightFrames++ > 3) {
                s_keypadHighlightFrames = 0;
                rows.left = 0;
                rows.top = 32;
                rows.right = 134;
                rows.bottom = 160;
                GetTextPlane(plane)
                    ->glyphSurface->Blt(&rows, NULL, NULL, DDBLT_COLORFILL, &g_clearBltFx);
            }
        }
    }
    return blitted;
}

Picture g_viewCachePicture;

Mesh g_roomMesh;

Picture g_whitePicture;

static BOOL s_fogEnabled;

void RenderViewMode(BOOL draw) {
    b32 moved = false;
    Texture* texture;
    HRESULT result;
    MapPosition* position;

    if (AnimateMove()) {
        moved = true;
    }
    if (g_scenePicture.visible) {
        BlitPicture(g_renderTarget, 0, 0, &g_scenePicture, DDBLTFAST_WAIT);
    }
    if (!draw) {
        if ((g_moveState == MOVE_STATE_DOOR_AHEAD || g_moveState == MOVE_STATE_DOOR_LEFT
             || g_moveState == MOVE_STATE_DOOR_RIGHT)
            && s_doorFrame > 1) {
            s_doorFrame--;
        }
        return;
    }
    g_viewport->Clear(1, &g_viewClearRect, D3DCLEAR_ZBUFFER);
    if (s_viewDirty) {
        if (!g_fixedLighting) {
            g_renderTarget->Blt(NULL, NULL, NULL, DDBLT_COLORFILL | DDBLT_WAIT, &g_clearBltFx);
        } else {
            BlitPicture(g_renderTarget, 0, 0, &g_whitePicture, DDBLTFAST_WAIT);
        }
        ShadeMesh(&g_roomMesh);
        ShadeMesh(&g_wallMesh);
        g_d3dDevice->BeginScene();
        if (g_deviceType != D3D_DEVICE_MMX) {
            g_d3dDevice->SetRenderState(D3DRENDERSTATE_CULLMODE, D3DCULL_CCW);
        }
        if (g_moveState == MOVE_STATE_STEP && s_moveProgress > CAMERA_DISTANCE) {
            texture = GetViewPaletteMode() ? &g_darkWallTexture : &g_roomTexture;
        } else {
            texture = GetAreaPaletteMode() ? &g_darkWallTexture : &g_roomTexture;
        }
        g_d3dDevice->SetRenderState(D3DRENDERSTATE_TEXTUREHANDLE, texture->handle);
        if (g_deviceType == D3D_DEVICE_RAMP) {
            result = g_d3dDevice->SetLightState(
                D3DLIGHTSTATE_MATERIAL,
                GetTextureMaterialHandle(texture, TEXTURE_SHADE_NORMAL)
            );
            if (result != D3D_OK) {
                TraceD3DCallError("lpD3DDev->SetLightState()@Rend3D()-1 returns ", result);
            }
        }
        if (s_fogEnabled != g_fixedLighting) {
            g_d3dDevice->SetRenderState(D3DRENDERSTATE_FOGENABLE, g_fixedLighting);
            s_fogEnabled = g_fixedLighting;
        }
        g_d3dDevice->DrawIndexedPrimitive(
            D3DPT_TRIANGLELIST,
            D3DVT_LVERTEX,
            g_roomMesh.vertices,
            g_roomMesh.vertexCount,
            g_roomMesh.indices,
            g_roomMesh.indexCount,
            D3DDP_DONOTUPDATEEXTENTS
        );
        g_d3dDevice->DrawIndexedPrimitive(
            D3DPT_TRIANGLELIST,
            D3DVT_LVERTEX,
            g_wallMesh.vertices,
            g_wallMesh.vertexCount,
            g_wallMesh.indices,
            g_wallMesh.indexCount,
            D3DDP_DONOTUPDATEEXTENTS
        );
        if (s_doorOpening && (g_moveState == MOVE_STATE_STEP || g_moveState == MOVE_STATE_LEFT)) {
            if (g_bilinearFiltering) {
                g_d3dDevice->SetRenderState(D3DRENDERSTATE_TEXTUREMAG, D3DFILTER_NEAREST);
                g_d3dDevice->SetRenderState(D3DRENDERSTATE_TEXTUREMIN, D3DFILTER_NEAREST);
            }
            if (g_moveState == MOVE_STATE_STEP || g_moveState == MOVE_STATE_LEFT
                || g_moveState == MOVE_STATE_RIGHT) {
                g_d3dDevice->DrawIndexedPrimitive(
                    D3DPT_TRIANGLELIST,
                    D3DVT_LVERTEX,
                    g_doorMesh.vertices,
                    g_doorMesh.vertexCount,
                    g_doorMesh.indices,
                    g_doorMesh.indexCount,
                    D3DDP_DONOTUPDATEEXTENTS
                );
            }
            if (g_bilinearFiltering) {
                g_d3dDevice->SetRenderState(D3DRENDERSTATE_TEXTUREMAG, D3DFILTER_LINEAR);
                g_d3dDevice->SetRenderState(D3DRENDERSTATE_TEXTUREMIN, D3DFILTER_LINEAR);
            }
        }
        DrawStairs();
        if (g_deviceType != D3D_DEVICE_MMX) {
            g_d3dDevice->SetRenderState(D3DRENDERSTATE_CULLMODE, D3DCULL_NONE);
        }
        g_hotspotCount = 0;
        memset(g_hotspots, 0, sizeof(g_hotspots));
        RenderTBox();
        RenderNPC(false);
        RenderEnemy(true, false, true);
        if (!moved) {
            g_viewCachePicture.surface->BltFast(0, 0, g_renderTarget, &g_viewCachePicture.rect, 0);
            s_viewDirty = false;
        }
    } else {
        BlitPicture(g_renderTarget, 0, 0, &g_viewCachePicture, 0);
        g_d3dDevice->BeginScene();
        texture = GetAreaPaletteMode() ? &g_darkWallTexture : &g_roomTexture;
        g_d3dDevice->SetRenderState(D3DRENDERSTATE_TEXTUREHANDLE, texture->handle);
        if (g_deviceType == D3D_DEVICE_RAMP) {
            result = g_d3dDevice->SetLightState(
                D3DLIGHTSTATE_MATERIAL,
                GetTextureMaterialHandle(texture, TEXTURE_SHADE_NORMAL)
            );
            if (result != D3D_OK) {
                TraceD3DCallError("lpD3DDev->SetLightState()@Rend3D()-2 returns ", result);
            }
        }
        if (g_moveState >= MOVE_STATE_DOOR_FIRST) {
            if (g_bilinearFiltering) {
                g_d3dDevice->SetRenderState(D3DRENDERSTATE_TEXTUREMAG, D3DFILTER_NEAREST);
                g_d3dDevice->SetRenderState(D3DRENDERSTATE_TEXTUREMIN, D3DFILTER_NEAREST);
            }
            if (g_moveState == MOVE_STATE_DOOR_AHEAD) {
                g_moveState = static_cast<u32>(AnimateDoor(&g_doorMesh));
                if (g_moveState == MOVE_STATE_STEP) {
                    s_doorFrame = 0;
                    s_doorOpening = true;
                    s_viewDirty = true;
                }
            } else if (g_moveState == MOVE_STATE_DOOR_BACK) {
                g_moveState = MOVE_STATE_BACK;
            } else if (g_moveState == MOVE_STATE_DOOR_LEFT) {
                g_moveState = static_cast<u32>(AnimateDoor(&g_doorMesh));
                if (g_moveState == MOVE_STATE_LEFT) {
                    s_doorFrame = 0;
                    s_doorOpening = true;
                    s_viewDirty = true;
                }
            } else if (g_moveState == MOVE_STATE_DOOR_RIGHT) {
                g_moveState = static_cast<u32>(AnimateDoor(&g_doorMesh));
                if (g_moveState == MOVE_STATE_RIGHT) {
                    s_doorFrame = 0;
                    s_doorOpening = true;
                    s_viewDirty = true;
                }
            }
            if (g_bilinearFiltering) {
                g_d3dDevice->SetRenderState(D3DRENDERSTATE_TEXTUREMAG, D3DFILTER_LINEAR);
                g_d3dDevice->SetRenderState(D3DRENDERSTATE_TEXTUREMIN, D3DFILTER_LINEAR);
            }
            RenderNPC(true);
        }
        if (moved) {
            s_viewDirty = true;
        }
        BlitFieldBackground();
        DrawHotspotMarks();
        if (g_moveState == MOVE_STATE_NONE) {
            position = GetMapPosition();
            UpdateFieldHud(position->x, position->y, position->direction);
        }
    }
    g_d3dDevice->EndScene();
    DrawSprites();
    BlitScreenLayers(0, SCREEN_LAYER_COUNT, 0);
    BlitTextPlanes(0, TEXT_PLANE_COUNT, 0);
    if (s_layerDragging) {
        DrawDragOutline();
    }
    if (!s_viewDirty && GetFieldBattleActive()) {
        BlitPicture(g_renderTarget, 208, 0, &g_fightBannerPicture, DDBLTFAST_SRCCOLORKEY);
    }
}

void RenderEventMode(BOOL draw) {
    if (g_scenePicture.visible) {
        BlitPicture(g_renderTarget, 0, 0, &g_scenePicture, DDBLTFAST_WAIT);
    } else {
        ClearDisplaySurface(g_renderTarget, NULL);
    }
    BlitPicture(g_renderTarget, 240, 365, &g_titleMenuPicture, DDBLTFAST_SRCCOLORKEY);
    if ((g_scenePicture.id > EVENT_CURSOR_DELAY_EXCLUSIVE_BEGIN
         && g_scenePicture.id < EVENT_CURSOR_DELAY_END)
        || g_scenePicture.id == EVENT_CURSOR_DELAY_SINGLE) {
        if (GetFrameCount() < INPUT_DELAY_FRAMES) {
            TickFrameCount();
            s_cursorArmed = false;
        } else {
            s_cursorArmed = true;
        }
    } else {
        s_cursorArmed = (g_scenePicture.id > EVENT_CURSOR_ACTIVE_EXCLUSIVE_BEGIN
                         && g_scenePicture.id < EVENT_CURSOR_ACTIVE_END)
                        || (g_scenePicture.id > EVENT_CURSOR_ACTIVE_ALT_EXCLUSIVE_BEGIN
                            && g_scenePicture.id < EVENT_CURSOR_ACTIVE_ALT_END)
                        || g_scenePicture.id == EVENT_CURSOR_ACTIVE_SINGLE;
    }
    if (DrawSprites()) {
        s_cursorArmed = true;
    }
    if (BlitTextPlanes(0, TEXT_PLANE_COUNT, 0)) {
        s_cursorArmed = true;
    }
}

void RenderSceneMode(BOOL draw) {
    if (draw) {
        if (g_scenePicture.visible) {
            BlitPicture(g_renderTarget, 0, 0, &g_scenePicture, DDBLTFAST_WAIT);
        } else {
            ClearDisplaySurface(g_renderTarget, NULL);
        }
        DrawSprites();
        if (GetSpriteMode() == SPRITE_LAYERS_PARTY_AND_TEXT) {
            BlitScreenLayers(0, 7, BLIT_LAYERS_ORDERED);
        } else {
            BlitScreenLayers(0, SCREEN_LAYER_COUNT, 0);
        }
        BlitTextPlanes(0, TEXT_PLANE_COUNT, SKIP_TEXT_PLANE(TEXT_PLANE_SCENE_HIDDEN));
    }
}

void RenderFieldView(BOOL draw) {
    static D3DTLVERTEX s_backdrop[4] = {
        D3DTLVERTEX(D3DVECTOR(160.0f, 4.0f, 0.0f), 1.0f, 0xffffffff, 0xff000000, 0.0f, 0.0f),
        D3DTLVERTEX(D3DVECTOR(480.0f, 4.0f, 0.0f), 1.0f, 0xffffffff, 0xff000000, 1.0f, 0.0f),
        D3DTLVERTEX(D3DVECTOR(160.0f, 324.0f, 0.0f), 1.0f, 0xffffffff, 0xff000000, 0.0f, 1.0f),
        D3DTLVERTEX(D3DVECTOR(480.0f, 324.0f, 0.0f), 1.0f, 0xffffffff, 0xff000000, 1.0f, 1.0f),
    };
    int vanishFrame;
    D3DVALUE light;
    D3DCOLOR specular;

    if (!draw) {
        return;
    }
    BlitPicture(g_renderTarget, 0, 0, &g_scenePicture, DDBLTFAST_WAIT);
    if (IsFieldObjectImageLit(GetObjectStateImageCode(0))) {
        vanishFrame = GetObjectVanishFrame(0);
        if (vanishFrame > OBJECT_VANISH_FRAME_COUNT) {
            vanishFrame = 7;
        }
        light = D3DVAL(vanishFrame) * 0.125f;
        specular = D3DRGB(light, light, light);
        s_backdrop[0].specular = s_backdrop[1].specular = s_backdrop[2].specular =
            s_backdrop[3].specular = specular;
    } else {
        s_backdrop[0].specular = s_backdrop[1].specular = s_backdrop[2].specular =
            s_backdrop[3].specular = 0xff000000;
    }
    g_viewport->Clear(1, &g_viewClearRect, D3DCLEAR_ZBUFFER);
    g_d3dDevice->BeginScene();
    memset(g_hotspots, 0, sizeof(g_hotspots));
    g_hotspotCount = 0;
    RenderEnemy(true, false, true);
    g_d3dDevice->EndScene();
    BlitFieldBackground();
    DrawHotspotMarks();
    BlitScreenLayers(0, 15, 0);
    BlitTextPlanes(0, 37, 0);
    if (GetFieldBattleActive()) {
        BlitPicture(g_renderTarget, 208, 0, &g_fightBannerPicture, DDBLTFAST_SRCCOLORKEY);
    }
}

Picture g_commandBarPicture;

void RenderPictureMode(BOOL draw) {
    if (draw) {
        ClearDisplaySurface(g_renderTarget, NULL);
        BlitPicture(g_renderTarget, 16, 16, &g_commandBarPicture, DDBLTFAST_SRCCOLORKEY);
        BlitPicture(
            g_renderTarget,
            0,
            40,
            &g_statusPicture,
            DDBLTFAST_SRCCOLORKEY | DDBLTFAST_WAIT
        );
        if (GetGameState() == GAME_STATE_STATUS && GetGamePhase() != STATUS_PHASE_NO_LAYERS) {
            BlitScreenLayers(0, 7, BLIT_LAYERS_ORDERED);
        }
        BlitTextPlanes(1, TEXT_PLANE_COUNT, 0);
    }
}

MarkerColor g_markerColors[WORLD_MAP_MARKER_COLOR_COUNT];

Picture g_mapMarkerPicture;

void RenderPanelMode(BOOL draw) {
    i16 x;
    i16 y;
    i16 screen;

    if (draw) {
        if (g_scenePicture.visible) {
            g_renderTarget->BltFast(0, 0, g_scenePicture.surface, &g_windowRect, DDBLTFAST_WAIT);
        } else {
            ClearDisplaySurface(g_renderTarget, NULL);
        }
        screen = GetWorldMapMarker(&x, &y);
        if (screen >= 0 && screen < MAP_SCREEN_COUNT) {
            x += g_mapScreenOffsets[screen].x;
            y += g_mapScreenOffsets[screen].y;
            if (x < 0) {
                x = 0;
            } else if (x >= MAP_MARKER_MAX_X) {
                x = MAP_MARKER_MAX_X;
            }
            if (y < 0) {
                y = 0;
            } else if (y >= MAP_MARKER_MAX_Y) {
                y = MAP_MARKER_MAX_Y;
            }
        }
        if (g_scenePicture.visible) {
            if (IsOddMapLayer()) {
                BlitPicture(
                    g_renderTarget,
                    0,
                    0,
                    &g_viewCachePicture,
                    DDBLTFAST_SRCCOLORKEY | DDBLTFAST_WAIT
                );
                if (screen >= 0 && screen < MAP_SCREEN_COUNT) {
                    BlitPicture(g_renderTarget, x, y, &g_mapMarkerPicture, DDBLTFAST_SRCCOLORKEY);
                }
            } else {
                if (screen >= 0 && screen < MAP_SCREEN_COUNT) {
                    BlitPicture(g_renderTarget, x, y, &g_mapMarkerPicture, DDBLTFAST_SRCCOLORKEY);
                }
                BlitPicture(
                    g_renderTarget,
                    0,
                    0,
                    &g_viewCachePicture,
                    DDBLTFAST_SRCCOLORKEY | DDBLTFAST_WAIT
                );
            }
        }
        DrawSprites();
        BlitScreenLayers(0, SCREEN_LAYER_COUNT, 0);
        BlitTextPlanes(0, TEXT_PLANE_COUNT, 0);
        if (s_layerDragging) {
            DrawDragOutline();
        }
    }
}

void RenderFieldMode(BOOL draw) {
    if (draw) {
        BlitPicture(g_renderTarget, 0, 0, &g_scenePicture, DDBLTFAST_WAIT);
        g_viewport->Clear(1, &g_viewClearRect, D3DCLEAR_ZBUFFER);
        g_d3dDevice->BeginScene();
        if (g_deviceType != D3D_DEVICE_MMX) {
            g_d3dDevice->SetRenderState(D3DRENDERSTATE_CULLMODE, D3DCULL_NONE);
        }
        memset(g_hotspots, 0, sizeof(g_hotspots));
        g_hotspotCount = 0;
        RenderEnemy(true, false, false);
        g_d3dDevice->EndScene();
        BlitFieldBackground();
        DrawHotspotMarks();
        BlitScreenLayers(0, SCREEN_LAYER_COUNT, 0);
        BlitTextPlanes(0, TEXT_PLANE_COUNT, 0);
        if (GetFieldBattleActive()) {
            BlitPicture(g_renderTarget, 208, 0, &g_fightBannerPicture, DDBLTFAST_SRCCOLORKEY);
        }
    }
}

void RenderBlankMode(BOOL draw) {
    if (draw) {
        ClearDisplaySurface(g_renderTarget, NULL);
        if (s_blankStep == BLANK_STEP_FIRST) {
            BlitPicture(
                g_renderTarget,
                0,
                40,
                &g_statusPicture,
                DDBLTFAST_SRCCOLORKEY | DDBLTFAST_WAIT
            );
            BlitTextPlanes(1, TEXT_PLANE_COUNT, 0);
            return;
        }
        if (s_blankStep == BLANK_STEP_SECOND) {
            BlitPicture(g_renderTarget, 0, 0, &g_scenePicture, DDBLTFAST_WAIT);
            DrawSceneSprites();
            DrawSceneOverlay();
        }
        BlitTextPlanes(1, TEXT_PLANE_COUNT, 0);
    }
}

void RenderStatusMode(BOOL draw) {
    if (draw) {
        ClearDisplaySurface(g_renderTarget, NULL);
        BlitPicture(
            g_renderTarget,
            0,
            40,
            &g_statusPicture,
            DDBLTFAST_SRCCOLORKEY | DDBLTFAST_WAIT
        );
        BlitTextPlanes(1, TEXT_PLANE_COUNT, 0);
    }
}

void RenderLayersMode(BOOL draw) {
    if (draw) {
        BlitScreenLayers(0, 7, BLIT_LAYERS_ORDERED);
        BlitTextPlanes(1, TEXT_PLANE_COUNT, 0);
    }
}

void RenderNothing(BOOL draw) {}

static DWORD s_lastDrawTime;

#define FRAME_INTERVAL 50

#ifdef GITEN_COMPAT
static BOOL s_frameClockStarted;
static DWORD s_frameClockStart;
static DWORD s_frameClockCount;

static void WaitForFrameDeadline(void) {
    DWORD now;
    LONG ahead;

    if (!s_frameClockStarted) {
        timeBeginPeriod(COMPAT_TIMER_RESOLUTION_MS);
        s_frameClockStarted = true;
    }
    now = timeGetTime();
    if (s_frameClockCount == COMPAT_FRAME_PASSES_PER_SECOND) {
        s_frameClockStart += COMPAT_FRAME_MILLISECONDS_PER_SECOND;
        s_frameClockCount = 0;
    }
    ahead = static_cast<LONG>(
        s_frameClockStart
        + s_frameClockCount * COMPAT_FRAME_MILLISECONDS_PER_SECOND / COMPAT_FRAME_PASSES_PER_SECOND
        - now
    );
    if (ahead > COMPAT_FRAME_PERIOD_MS || ahead < -COMPAT_FRAME_MAX_LAG_MS) {
        s_frameClockStart = now;
        s_frameClockCount = 0;
    } else if (ahead > 0) {
        Sleep(ahead);
    }
    s_frameClockCount++;
}

#endif

void RenderFrame(void) {
    BOOL draw = true;
    DWORD now;
    HRESULT result;

    if (s_directXReady && s_appActive) {
        RestoreSurfaces(true);
        StepScreenFade();
        now = timeGetTime();
        if ((g_renderMode & RENDER_MODE_MASK) && now - s_lastDrawTime < FRAME_INTERVAL
            && !s_viewChanged) {
            draw = false;
        } else {
            s_lastDrawTime = now;
        }
        s_renderModes[g_renderMode & RENDER_MODE_MASK](draw);
        if (draw && (g_fadeMode != SCREEN_FADE_NONE || s_screenCovered)) {
            DrawScreenFade();
        }
        s_viewChanged = false;
        DrawMouseCursor();
#ifdef GITEN_COMPAT
        WaitForFrameDeadline();
#endif
        g_ddraw->WaitForVerticalBlank(DDWAITVB_BLOCKBEGIN, NULL);
        if (draw) {
            if (g_deviceType == D3D_DEVICE_HAL) {
                while ((result = g_primarySurface->Flip(NULL, DDFLIP_WAIT)) != DD_OK) {
                    if (result == DDERR_SURFACELOST && !RestoreSurfaces(s_appActive)) {
                        break;
                    }
                    if (result != DDERR_WASSTILLDRAWING) {
                        break;
                    }
                }
            } else {
                g_primarySurface->BltFast(0, 0, g_renderTarget, &g_windowRect, DDBLTFAST_WAIT);
            }
        }
    }
}

void BuildQuadMesh(Mesh* mesh) {
    i32 pass;
    i32 quad;
    i32 k;

    mesh->vertices = new D3DTLVERTEX[48];
    mesh->indices = new u16[72];
    for (pass = 0; pass < 2; pass++) {
        for (quad = 0; quad < 6; quad++) {
            for (k = 0; k < 6; k++) {
                mesh->indices[mesh->indexCount] = mesh->vertexCount + s_quadIndices[k];
                mesh->indexCount++;
            }
            for (k = 0; k < 4; k++, mesh->vertexCount++) {
                mesh->vertices[mesh->vertexCount].sx = 0;
                mesh->vertices[mesh->vertexCount].sz = 0;
                mesh->vertices[mesh->vertexCount].sy = D3DVAL(s_quadY[quad * 4 + k]);
                mesh->vertices[mesh->vertexCount].color = 0xffffffff;
                mesh->vertices[mesh->vertexCount].specular = 0;
                mesh->vertices[mesh->vertexCount].tu = s_quadUV[quad * 4 + k][0];
                mesh->vertices[mesh->vertexCount].tv = s_quadUV[quad * 4 + k][1];
            }
        }
    }
}

void FreeMesh(Mesh* mesh) {
    if (mesh->vertices != NULL) {
        delete[] mesh->vertices;
    }
    if (mesh->indices != NULL) {
        delete[] mesh->indices;
    }
    mesh->indexCount = 0;
    mesh->vertexCount = 0;
}

void BuildRoomMesh(Mesh* mesh, i32 cols, i32 rows) {
    i32 layer;
    i32 col;
    i32 row;
    i32 k;
    i32 x;
    i32 z;
    i32 x0;
    i32 z0;

    mesh->vertices = new D3DTLVERTEX[cols * rows * 8];
    mesh->indices = new u16[cols * rows * 12];
    mesh->vertexCount = 0;
    mesh->indexCount = 0;
    z0 = (rows / 2) * 320;
    for (layer = 0; layer < 2; layer++) {
        z = z0;
        for (col = 0; col < cols; col++) {
            x0 = -(cols / 2) * 320;
            x = x0;
            for (row = 0; row < rows; row++) {
                for (k = 0; k < 6; k++) {
                    if (layer == 0) {
                        mesh->indices[mesh->indexCount++] = s_floorIndices[k] + mesh->vertexCount;
                    } else {
                        mesh->indices[mesh->indexCount++] = s_ceilingIndices[k] + mesh->vertexCount;
                    }
                }
                for (k = 0; k < 4; k++, mesh->vertexCount++) {
                    mesh->vertices[mesh->vertexCount].sx = D3DVAL(s_cellCorner[k][0] + x);
                    mesh->vertices[mesh->vertexCount].sz = D3DVAL(z + s_cellCorner[k][1]);
                    mesh->vertices[mesh->vertexCount].specular = 0;
                    if (layer == 0) {
                        mesh->vertices[mesh->vertexCount].sy = 0;
                        if (g_deviceType == D3D_DEVICE_HAL) {
                            mesh->vertices[mesh->vertexCount].tu = s_hardwareAtlasUV[0][k][0];
                            mesh->vertices[mesh->vertexCount].tv = s_hardwareAtlasUV[0][k][1];
                        } else {
                            mesh->vertices[mesh->vertexCount].tu = s_softwareAtlasUV[0][k][0];
                            mesh->vertices[mesh->vertexCount].tv = s_softwareAtlasUV[0][k][1];
                        }
                    } else {
                        mesh->vertices[mesh->vertexCount].sy = 320.0f;
                        if (g_deviceType == D3D_DEVICE_HAL) {
                            mesh->vertices[mesh->vertexCount].tu = s_hardwareAtlasUV[1][k][0];
                            mesh->vertices[mesh->vertexCount].tv = s_hardwareAtlasUV[1][k][1];
                        } else {
                            mesh->vertices[mesh->vertexCount].tu = s_softwareAtlasUV[1][k][0];
                            mesh->vertices[mesh->vertexCount].tv = s_softwareAtlasUV[1][k][1];
                        }
                    }
                }
                x += 320;
            }
            z -= 320;
        }
    }
}

void AllocWallMesh(Mesh* mesh) {
    mesh->vertices = new D3DTLVERTEX[1936];
    mesh->indices = new u16[2904];
}

void ResetCamera(void) {
    g_viewDirection = GetMapPosition()->direction;
    g_cameraFrom.x = s_cameraOffsets[g_viewDirection][0];
    g_cameraFrom.z = s_cameraOffsets[g_viewDirection][1];
    g_billboardX = s_billboardAxes[g_viewDirection][0];
    g_billboardZ = s_billboardAxes[g_viewDirection][1];
    SetViewMatrix(g_viewMatrix, g_cameraFrom, g_cameraAt);
    g_d3dDevice->SetTransform(D3DTRANSFORMSTATE_VIEW, &g_viewMatrix);
    BlitImage(
        g_screenLayers[SCREEN_LAYER_NAVIGATION]->surface,
        g_compassImages[g_viewDirection],
        32,
        32
    );
}

Mesh g_wallMesh;

Mesh g_doorMesh;

void BuildRoomGeometry(void) {
    i32 partyX;
    i32 partyY;
    u16 width;
    u16 height;
    u16* walls;
    i16 area;
    i32 startX;
    i32 countX;
    i32 offsetX;
    i32 startY;
    i32 countY;
    i32 offsetY;
    i32 mapX;
    i32 mapY;
    i32 wrapX;
    i32 wrapY;
    i32 cellX;
    i32 cellZ;
    u16 cell;
    u16 kind;
    u32 side;
    u32 corner;
    u32 k;
    MapPosition* position;

    s_viewChanged = s_viewDirty = true;
    position = GetMapPosition();
    partyX = position->x;
    partyY = position->y;
    GetMapSize(reinterpret_cast<i16*>(&width), reinterpret_cast<i16*>(&height));
    walls = GetWallMap();
    area = GetCurrentArea();
    if (area != AREA_WRAP_X && area != AREA_WRAP_XY) {
        if (partyX <= ROOM_RADIUS) {
            offsetX = -partyX;
            startX = 0;
            countX = width > partyX + ROOM_RADIUS + 1 ? partyX + ROOM_RADIUS + 1 : width;
        } else {
            startX = partyX - ROOM_RADIUS;
            offsetX = -ROOM_RADIUS;
            countX =
                width - partyX + ROOM_RADIUS < ROOM_SPAN ? width - partyX + ROOM_RADIUS : ROOM_SPAN;
        }
    } else {
        if (partyX <= ROOM_RADIUS) {
            startX = partyX + width - ROOM_RADIUS;
        } else {
            startX = partyX - ROOM_RADIUS;
        }
        countX = ROOM_SPAN;
        offsetX = -ROOM_RADIUS;
    }
    if (area == AREA_WRAP_XY) {
        if (partyY <= ROOM_RADIUS) {
            startY = partyY + height - ROOM_RADIUS;
        } else {
            startY = partyY - ROOM_RADIUS;
        }
        countY = ROOM_SPAN;
        offsetY = ROOM_RADIUS;
    } else if (partyY <= ROOM_RADIUS) {
        startY = 0;
        offsetY = partyY;
        countY = height > partyY + ROOM_RADIUS + 1 ? partyY + ROOM_RADIUS + 1 : height;
    } else {
        startY = partyY - ROOM_RADIUS;
        offsetY = ROOM_RADIUS;
        countY =
            height - partyY + ROOM_RADIUS < ROOM_SPAN ? height - partyY + ROOM_RADIUS : ROOM_SPAN;
    }
    g_wallMesh.indexCount = 0;
    g_wallMesh.vertexCount = 0;
    for (mapY = startY, cellZ = offsetY * CELL_SIZE; mapY < startY + countY;
         mapY++, cellZ -= CELL_SIZE) {
        for (mapX = startX, cellX = offsetX * CELL_SIZE; mapX < startX + countX;
             mapX++, cellX += CELL_SIZE) {
            wrapY = mapY;
            if (mapY >= height) {
                wrapY -= height;
            }
            wrapX = mapX;
            if (mapX >= width) {
                wrapX -= width;
            }
            cell = walls[wrapY * width + wrapX];
            for (side = 0; side < 8; side += 2) {
                kind = cell & 0xf;
                if (kind > WALL_KIND_NONE && kind != WALL_KIND_INVISIBLE_BARRIER) {
                    for (k = 0; k < 6; k++) {
                        g_wallMesh.indices[g_wallMesh.indexCount++] =
                            g_wallMesh.vertexCount + s_wallQuadIndices[k];
                    }
                    for (corner = 0; corner < 4; corner++, g_wallMesh.vertexCount++) {
                        g_wallMesh.vertices[g_wallMesh.vertexCount].sx =
                            D3DVAL(s_wallCorners[(corner & 1) + side][0] + cellX);
                        g_wallMesh.vertices[g_wallMesh.vertexCount].sz =
                            D3DVAL(s_wallCorners[(corner & 1) + side][1] + cellZ);
                        g_wallMesh.vertices[g_wallMesh.vertexCount].sy =
                            corner < 2 ? WALL_TOP : 0.0f;
                        g_wallMesh.vertices[g_wallMesh.vertexCount].specular = 0;
                        if (kind > WALL_KIND_PLAIN_ATLAS_LAST && kind != WALL_KIND_UNBARRED_DOOR) {
                            if (g_deviceType == D3D_DEVICE_HAL) {
                                g_wallMesh.vertices[g_wallMesh.vertexCount].tu =
                                    s_hardwareAtlasUV[2][corner][0];
                                g_wallMesh.vertices[g_wallMesh.vertexCount].tv =
                                    s_hardwareAtlasUV[2][corner][1];
                            } else {
                                g_wallMesh.vertices[g_wallMesh.vertexCount].tu =
                                    s_softwareAtlasUV[2][corner][0];
                                g_wallMesh.vertices[g_wallMesh.vertexCount].tv =
                                    s_softwareAtlasUV[2][corner][1];
                            }
                        } else if (g_deviceType == D3D_DEVICE_HAL) {
                            g_wallMesh.vertices[g_wallMesh.vertexCount].tu =
                                s_hardwareAtlasUV[3][corner][0];
                            g_wallMesh.vertices[g_wallMesh.vertexCount].tv =
                                s_hardwareAtlasUV[3][corner][1];
                        } else {
                            g_wallMesh.vertices[g_wallMesh.vertexCount].tu =
                                s_softwareAtlasUV[3][corner][0];
                            g_wallMesh.vertices[g_wallMesh.vertexCount].tv =
                                s_softwareAtlasUV[3][corner][1];
                        }
                    }
                }
                cell >>= 4;
            }
        }
    }
    UpdateAreaPalette();
}

i32 GetWallCode(i32 x, i32 y, i32 side, i32 width, i32 height) {
    i32 wall;
    u16 cell = GetWallMap()[y * width + x];

    switch (side % 4) {
        case VIEW_NORTH:
            wall = cell & 0xf;
            break;
        case VIEW_EAST:
            wall = (cell >> 4) & 0xf;
            break;
        case VIEW_SOUTH:
            wall = (cell >> 8) & 0xf;
            break;
        case VIEW_WEST:
            wall = cell >> 12;
            break;
    }
    return wall;
}

void RepeatPadMove(BOOL turn) {
    if (g_heldPadButton && g_renderMode == RENDER_MODE_VIEW && !s_screenSaved
        && !g_screenLayers[SCREEN_LAYER_PANEL]->visible) {
        if (turn) {
            switch (g_heldPadButton) {
                case PAD_RELEASED:
                    break;
                case PAD_FORWARD:
                    MoveForwardCommand(true);
                    break;
                case PAD_BACK:
                    TurnAroundCommand(true);
                    break;
                case PAD_LEFT:
                    TurnLeftCommand(true);
                    break;
                case PAD_RIGHT:
                    TurnRightCommand(true);
                    break;
            }
        } else {
            switch (g_heldPadButton) {
                case PAD_RELEASED:
                    break;
                case PAD_FORWARD:
                    MoveForwardCommand(true);
                    break;
                case PAD_BACK:
                    MoveBackCommand(true);
                    break;
                case PAD_LEFT:
                    MoveLeftCommand(true);
                    break;
                case PAD_RIGHT:
                    MoveRightCommand(true);
                    break;
            }
        }
    }
}

i32 ClickMenuBar(u32 x, u32 y) {
    i32 button;

    if (y < MENU_BAR_TOP || y >= MENU_BAR_BOTTOM) {
        return 0;
    }
    for (button = 0; button < MENU_BUTTON_COUNT; button++) {
        if (x >= g_menuButtonX[button] && x < g_menuButtonX[button] + MENU_BUTTON_WIDTH) {
            BlitImage(
                g_screenLayers[SCREEN_LAYER_MENU_BAR]->surface,
                g_menuButtonImages[button].pressed,
                g_menuButtonX[button],
                MENU_BAR_TOP
            );
            if (button >= 0 && button < MENU_BUTTON_AUTOMAP) {
                if (g_renderMode == RENDER_MODE_PANEL
                    && button + MENU_LAYER_OFFSET == SCREEN_LAYER_NAVIGATION) {
                    g_screenLayers[SCREEN_LAYER_NAVIGATION]->visible = false;
                } else {
                    g_screenLayers[button + MENU_LAYER_OFFSET]->visible =
                        !g_screenLayers[button + MENU_LAYER_OFFSET]->visible;
                }
                return button + MENU_LAYER_OFFSET;
            }
            if (button == MENU_BUTTON_AUTOMAP) {
                OpenAutomap();
                BlitImage(
                    g_screenLayers[SCREEN_LAYER_MENU_BAR]->surface,
                    IDB_BITMAP297,
                    g_menuButtonX[MENU_BUTTON_AUTOMAP],
                    MENU_BAR_TOP
                );
                g_screenLayers[SCREEN_LAYER_MENU_BAR]->visible = false;
            } else if (button == MENU_BUTTON_FIELD_MENU) {
                OpenFieldMenu();
                BlitImage(
                    g_screenLayers[SCREEN_LAYER_MENU_BAR]->surface,
                    IDB_BITMAP70,
                    g_menuButtonX[MENU_BUTTON_FIELD_MENU],
                    MENU_BAR_TOP
                );
                g_screenLayers[SCREEN_LAYER_MENU_BAR]->visible = false;
            }
            return button + MENU_LAYER_OFFSET;
        }
    }
    return 0;
}

void RestoreTextures(void) {
    Texture* texture;
    int i;
    int j;

    RestoreTexture(&g_textBoxTexture);
    RestoreTexture(&g_roomTexture);
    texture = g_enemyTextures[0];
    for (i = 0; i < FIELD_LAYER_COUNT; i++) {
        for (j = 0; j < ENEMY_TEXTURE_FRAMES; j++) {
            RestoreTexture(texture);
            texture++;
        }
    }
    texture = g_objectTextures;
    for (i = 0; i < OBJECT_TEXTURE_COUNT; i++) {
        RestoreTexture(texture);
        texture++;
    }
    RestoreTexture(&g_npcTexture);
    RestoreTexture(&g_stairsUpTexture);
    RestoreTexture(&g_stairsDownTexture);
    RestoreTexture(&g_darkWallTexture);
}

LRESULT CALLBACK MainWindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    switch (message) {
        case WM_DESTROY:
            ReleaseGraphics();
            RestoreCursorClip(&g_savedClipRect);
            PostQuitMessage(0);
            break;
        case WM_ACTIVATEAPP:
            s_appActive = wparam;
            SetInputAcquired(s_appActive);
            if (s_appActive) {
                if (g_savedClipRect.right != 0) {
                    RestoreCursorClip(&g_windowRect);
                }
                RestoreTextures();
            } else {
                RestoreCursorClip(&g_savedClipRect);
            }
            break;
        case WM_SETCURSOR:
            SetCursor(NULL);
            break;
        case WM_KEYDOWN:
            if (wparam == VK_ESCAPE) {
                RestoreCursorClip(&g_savedClipRect);
                ClearScreenSurfaces();
                g_ddraw->FlipToGDISurface();
                if (MessageBox(
                        g_mainWindow,
                        "\217\111\227\271\202\265\202\334\202\267\202\251\201\110" /* 終了しますか？ */
                        ,
                        "DDSWIN",
                        MB_YESNO | MB_DEFBUTTON2 | MB_SYSTEMMODAL
                    )
                    != IDYES) {
                    RestoreCursorClip(&g_windowRect);
                } else {
                    DestroyWindow(window);
                }
            }
            break;
        case WM_SYSCOMMAND:
            if (wparam == SC_SCREENSAVE) {
                return 0;
            }
            if (wparam == SC_KEYMENU) {
                return 0;
            }
            if (wparam == SC_CLOSE) {
                RestoreCursorClip(&g_savedClipRect);
                ClearScreenSurfaces();
                g_ddraw->FlipToGDISurface();
                if (MessageBox(
                        g_mainWindow,
                        "\217\111\227\271\202\265\202\334\202\267\202\251\201\110" /* 終了しますか？ */
                        ,
                        "DDSWIN",
                        MB_YESNO | MB_DEFBUTTON2 | MB_SYSTEMMODAL
                    )
                    != IDYES) {
                    RestoreCursorClip(&g_windowRect);
                    return 0;
                }
            }
            break;
    }
    return DefWindowProc(window, message, wparam, lparam);
}

void ResetDisplayGlobals(void) {
    s_directXReady = false;
    s_viewDirty = false;
    g_windowRect.left = 0;
    g_windowRect.top = 0;
    g_viewClearRect.x1 = 0;
    g_viewClearRect.y1 = 0;
    s_appActive = true;
    g_viewClearRect.x2 = g_windowRect.right = SCREEN_WIDTH;
    g_viewClearRect.y2 = g_windowRect.bottom = SCREEN_HEIGHT;
    srand(timeGetTime());
    ZeroMemory(&g_clearBltFx, sizeof(g_clearBltFx));
    g_clearBltFx.dwSize = sizeof(g_clearBltFx);
}

b32 CreateMainWindow(HINSTANCE instance) {
    WNDCLASS windowClass;
    LONG width;
    LONG height;

    ResetDisplayGlobals();
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = MainWindowProc;
    windowClass.cbClsExtra = 0;
    windowClass.cbWndExtra = 4;
    windowClass.hInstance = instance;
    windowClass.hIcon = LoadIcon(instance, IDI_APPLICATION);
    windowClass.hCursor = NULL;
    windowClass.hbrBackground = GetStockBrush(BLACK_BRUSH);
    windowClass.lpszMenuName = NULL;
    windowClass.lpszClassName = "CLASSSDDSWIN";
    if (!RegisterClass(&windowClass)) {
        return false;
    }
    width = g_windowRect.right;
    height = g_windowRect.bottom;
    g_mainWindow = CreateWindowEx(
        0,
        "CLASSSDDSWIN",
        "DDSWIN",
        WS_POPUP | WS_VISIBLE | WS_SYSMENU,
        0,
        0,
        width,
        height,
        NULL,
        NULL,
        instance,
        NULL
    );
    if (g_mainWindow == NULL) {
        return false;
    }
    g_ime.Enable(g_mainWindow, false);
    return true;
}

POINT g_cursorPos;

u8 PollInput(void) {
    u8 buttons = PollMouseButtons();

    GetCursorPos(&g_cursorPos);
    reinterpret_cast<void (*)(u8, LONG, LONG)>(SetMouseState)(
        buttons,
        g_cursorPos.x,
        g_cursorPos.y
    );
    PollJoystick();
    return buttons;
}

b32 MoveForwardCommand(i16 nextPhase) {
    b32 moved = false;
    i16 step = StepParty(MOVE_FORWARD);

    if (step) {
        UpdateAreaPalette();
        UpdateViewPalette();
        if (nextPhase) {
            NextGamePhase();
        }
        g_viewDirection = GetMapPosition()->direction;
        g_moveState = step == STEP_WALK ? MOVE_STATE_STEP : MOVE_STATE_DOOR_AHEAD;
        moved = true;
        PressPadButton(PAD_FORWARD, true);
    }
    return moved;
}

b32 TurnAroundCommand(i16 nextPhase) {
    b32 moved = false;

    if (FindObjectAtParty() < 0) {
        if (nextPhase) {
            NextGamePhase();
        }
        g_viewDirection = GetMapPosition()->direction;
        moved = true;
        g_moveState = MOVE_STATE_TURN_AROUND;
        PressPadButton(PAD_BACK, true);
    }
    return moved;
}

b32 MoveBackCommand(i16 nextPhase) {
    b32 moved = false;
    i16 step = StepParty(MOVE_BACK);

    if (step) {
        UpdateAreaPalette();
        UpdateViewPalette();
        if (nextPhase) {
            NextGamePhase();
        }
        g_viewDirection = GetMapPosition()->direction;
        g_moveState = step == STEP_WALK ? MOVE_STATE_BACK : MOVE_STATE_DOOR_BACK;
        moved = true;
        PressPadButton(PAD_BACK, true);
    }
    return moved;
}

b32 TurnLeftCommand(i16 nextPhase) {
    b32 moved = false;

    if (FindObjectAtParty() < 0) {
        if (nextPhase) {
            NextGamePhase();
        }
        g_viewDirection = GetMapPosition()->direction;
        moved = true;
        g_moveState = MOVE_STATE_TURN_LEFT;
        PressPadButton(PAD_LEFT, true);
    }
    return moved;
}

b32 MoveLeftCommand(i16 nextPhase) {
    b32 moved = false;
    i16 step = StepParty(MOVE_LEFT);

    if (step) {
        UpdateAreaPalette();
        UpdateViewPalette();
        if (nextPhase) {
            NextGamePhase();
        }
        g_viewDirection = GetMapPosition()->direction;
        g_moveState = step == STEP_WALK ? MOVE_STATE_LEFT : MOVE_STATE_DOOR_LEFT;
        moved = true;
        PressPadButton(PAD_LEFT, true);
    }
    return moved;
}

b32 TurnRightCommand(i16 nextPhase) {
    b32 moved = false;

    if (FindObjectAtParty() < 0) {
        if (nextPhase) {
            NextGamePhase();
        }
        g_viewDirection = GetMapPosition()->direction;
        moved = true;
        g_moveState = MOVE_STATE_TURN_RIGHT;
        PressPadButton(PAD_RIGHT, true);
    }
    return moved;
}

b32 MoveRightCommand(i16 nextPhase) {
    b32 moved = false;
    i16 step = StepParty(MOVE_RIGHT);

    if (step) {
        UpdateAreaPalette();
        UpdateViewPalette();
        if (nextPhase) {
            NextGamePhase();
        }
        g_viewDirection = GetMapPosition()->direction;
        g_moveState = step == STEP_WALK ? MOVE_STATE_RIGHT : MOVE_STATE_DOOR_RIGHT;
        moved = true;
        PressPadButton(PAD_RIGHT, true);
    }
    return moved;
}

b32 RunJoystickMove(void) {
    BOOL moved;

    if (!s_screenSaved) {
        if (s_joystickBits & JOY_UP) {
            moved = MoveForwardCommand(true);
        } else if (s_joystickBits & JOY_DOWN) {
            if (s_joystickBits & JOY_SIDESTEP) {
                moved = MoveBackCommand(true);
            } else {
                moved = TurnAroundCommand(true);
            }
        } else if (s_joystickBits & JOY_LEFT) {
            if (s_joystickBits & JOY_SIDESTEP) {
                moved = MoveLeftCommand(true);
            } else {
                moved = TurnLeftCommand(true);
            }
        } else if (s_joystickBits & JOY_RIGHT) {
            if (s_joystickBits & JOY_SIDESTEP) {
                moved = MoveRightCommand(true);
            } else {
                moved = TurnRightCommand(true);
            }
        } else {
            return false;
        }
        if (moved) {
            return true;
        }
    }
    return false;
}

#define MENU_BAR_HIDE_Y 32

static b32 s_padHeld;

RECT g_dragRect;

#ifdef GITEN_BUGFIX
#define JOY_DIRECTIONS (JOY_UP | JOY_DOWN | JOY_LEFT | JOY_RIGHT)

static i32 s_heldPanelRelease = SCREEN_LAYER_NONE;

static b32 s_pressedOutsidePick;

static u32 s_heldJoystickBits;

static b32 IsClockAtTickBoundary(void) {
    return g_clock.frames == g_clock.framesPerTick;
}

static b32 CanHoldBattleInput(void) {
    return GetFieldBattleActive() && GetPickMode() == PARTY_COMMAND_WAIT_MEMBER
           && g_renderMode == RENDER_MODE_VIEW && !g_screenLayers[SCREEN_LAYER_PANEL]->visible;
}

static b32 CanPressPartyPanel(void) {
    i32 i;

    if (g_screenLayers[SCREEN_LAYER_PANEL]->visible) {
        return false;
    }
    for (i = 0; i < TEXT_PLANE_COUNT; i++) {
        if (GetTextPlane(i)->visible) {
            return false;
        }
    }
    return true;
}

static void ApplyHeldPanelRelease(void) {
    i32 slot = s_heldPanelRelease;

    if (slot == SCREEN_LAYER_NONE) {
        return;
    }
    if (!CanHoldBattleInput() || !CanPressPartyPanel()) {
        s_heldPanelRelease = SCREEN_LAYER_NONE;
        return;
    }
    if (!IsClockAtTickBoundary()) {
        return;
    }
    s_heldPanelRelease = SCREEN_LAYER_NONE;
    ReleasePartyPanel(slot, false);
}

static void ReleaseOrHoldPartyPanel(i32 slot, b32 dragged) {
    if (dragged || !GetFieldBattleActive() || g_renderMode != RENDER_MODE_VIEW) {
        ReleasePartyPanel(slot, dragged);
        return;
    }
    if (s_pressedOutsidePick && GetPickMode() == PARTY_COMMAND_WAIT_MEMBER) {
        s_heldPanelRelease = slot;
        ApplyHeldPanelRelease();
    }
}
#endif

void HandleInput(u8 buttons) {
    ScreenLayer* layer;
    b32 busy;
    i32 i;

    if (!s_immediateInput && GetFrameCount() < INPUT_DELAY_FRAMES) {
        return;
    }
#ifdef GITEN_BUGFIX
    ApplyHeldPanelRelease();
    if (s_layerDragging || !CanHoldBattleInput()) {
        s_heldJoystickBits = 0;
    }
    if (!s_layerDragging && g_renderMode == RENDER_MODE_VIEW
        && !g_screenLayers[SCREEN_LAYER_PANEL]->visible) {
        if (!GetFieldBattleActive() || GetTickElapsed()) {
            if (s_heldJoystickBits != 0 && !(s_joystickBits & JOY_DIRECTIONS)) {
                s_joystickBits = s_heldJoystickBits;
            }
            s_heldJoystickBits = 0;
            if (RunJoystickMove()) {
                return;
            }
        } else if (IsClockAtTickBoundary()) {
            s_heldJoystickBits = 0;
        } else if (CanHoldBattleInput() && (s_joystickBits & JOY_DIRECTIONS)) {
            s_heldJoystickBits = s_joystickBits;
        }
    }
#else
    if (!s_layerDragging && g_renderMode == RENDER_MODE_VIEW
        && !g_screenLayers[SCREEN_LAYER_PANEL]->visible) {
        if (!GetFieldBattleActive() || GetTickElapsed()) {
            if (RunJoystickMove()) {
                return;
            }
        }
    }
#endif
    busy = false;
    switch (buttons & MOUSE_BUTTON_STATE_MASK) {
        case MOUSE_BUTTON_STATE_UP:
            if (s_layerDragging) {
                s_pressedLayer = SCREEN_LAYER_NONE;
                s_layerDragging = false;
            }
            break;
        case MOUSE_BUTTON_STATE_HELD:
            if (s_layerDragging) {
                if (s_pressedLayer < SCREEN_LAYER_COUNT) {
                    if (g_dragRect.left != g_cursorPos.x - g_dragOffset.x
                        || g_dragRect.top != g_cursorPos.y - g_dragOffset.y) {
                        s_dragMoved = true;
                    }
                    g_dragRect.left = g_cursorPos.x - g_dragOffset.x;
                    g_dragRect.top = g_cursorPos.y - g_dragOffset.y;
                    layer = g_screenLayers[s_pressedLayer];
                    g_dragRect.right = layer->source.right + g_dragRect.left;
                    g_dragRect.bottom = layer->source.bottom + g_dragRect.top;
                }
            } else if (s_pressedLayer == SCREEN_LAYER_NAVIGATION) {
                s_padHeld = PadButtonAtPoint(g_cursorPos.x, g_cursorPos.y);
                if (s_padHeld) {
                    RepeatPadMove(true);
                }
            }
            return;
        case MOUSE_BUTTON_STATE_PRESSED:
            if (GetFrameCount() >= INPUT_DELAY_FRAMES) {
                ReleaseGraphics();
                RestoreCursorClip(&g_savedClipRect);
                PostQuitMessage(0);
                return;
            }
#ifdef GITEN_BUGFIX
            s_heldPanelRelease = SCREEN_LAYER_NONE;
            s_pressedOutsidePick = GetPickMode() == PARTY_COMMAND_WAIT_MEMBER;
#endif
            s_dragMoved = false;
            s_layerDragging = false;
            s_pressedLayer = LayerAtPoint(g_cursorPos.x, g_cursorPos.y);
            if (g_screenLayers[SCREEN_LAYER_PANEL]->visible) {
                if (s_pressedLayer == SCREEN_LAYER_PANEL) {
                    s_clickedButton = ClickPanelCommand(g_cursorPos.y);
                    if (s_clickedButton > 0) {
                        g_screenLayers[SCREEN_LAYER_PANEL]->visible = false;
                        ClearPanelLayerSurface();
                    }
                }
                return;
            }
            switch (s_pressedLayer) {
                case SCREEN_LAYER_MENU_BAR:
                    s_clickedButton = ClickMenuBar(g_cursorPos.x, g_cursorPos.y);
                    return;
                case SCREEN_LAYER_PANEL:
                    if (s_clickedButton > 0) {
                        g_screenLayers[SCREEN_LAYER_PANEL]->visible = false;
                        ClearPanelLayerSurface();
                    }
                    return;
                case SCREEN_LAYER_ICON:
                    g_screenLayers[SCREEN_LAYER_MOON_PHASE]->visible =
                        !g_screenLayers[SCREEN_LAYER_MOON_PHASE]->visible;
                    return;
                case SCREEN_LAYER_NAVIGATION:
                    s_dragMoved = false;
                    s_layerDragging = false;
                    RepeatPadMove(true);
                    if (g_heldPadButton != PAD_RELEASED) {
                        s_padHeld = true;
                        return;
                    }
                    g_heldPadButton = PAD_NONE;
                case SCREEN_LAYER_LOCATION:
                case SCREEN_LAYER_CURRENCY:
                case SCREEN_LAYER_AUTOMAP:
                case SCREEN_LAYER_FIRST_PANEL:
                case SCREEN_LAYER_FIRST_PANEL + 1:
                case SCREEN_LAYER_FIRST_PANEL + 2:
                case SCREEN_LAYER_FIRST_PANEL + 3:
                case SCREEN_LAYER_FIRST_PANEL + 4:
                case SCREEN_LAYER_FIRST_PANEL + 5:
                    for (i = 0; i < TEXT_PLANE_COUNT; i++) {
                        busy |= GetTextPlane(i)->visible;
                    }
                    s_dragMoved = false;
                    s_layerDragging = false;
                    if (busy) {
                        return;
                    }
                    layer = g_screenLayers[s_pressedLayer];
                    g_dragRect.left = layer->source.left + layer->x;
                    g_dragRect.top = layer->source.top + layer->y;
                    g_dragRect.right = layer->source.right + layer->x;
                    g_dragRect.bottom = layer->source.bottom + layer->y;
                    g_dragOffset.x = g_cursorPos.x - layer->x;
                    g_dragOffset.y = g_cursorPos.y - layer->y;
                    s_layerDragging = true;
                    return;
                default:
                    ClickHotspotAt(g_cursorPos.x, g_cursorPos.y);
                    return;
            }
        case MOUSE_BUTTON_STATE_RELEASED:
            if (s_pressedLayer == SCREEN_LAYER_MENU_BAR) {
                if (s_clickedButton > 0) {
                    BlitImage(
                        g_screenLayers[SCREEN_LAYER_MENU_BAR]->surface,
                        g_menuButtonImages[s_clickedButton - MENU_LAYER_OFFSET].up,
                        g_menuButtonX[s_clickedButton - MENU_LAYER_OFFSET],
                        MENU_BAR_TOP
                    );
                }
            } else if (s_layerDragging && s_pressedLayer < SCREEN_LAYER_COUNT) {
                if (s_pressedLayer > SCREEN_LAYER_NONPARTY_LAST) {
#ifdef GITEN_BUGFIX
                    ReleaseOrHoldPartyPanel(s_pressedLayer, s_dragMoved);
#else
                    ReleasePartyPanel(s_pressedLayer, s_dragMoved);
#endif
                } else {
                    PlaceDraggedLayer(s_pressedLayer);
                }
            }
            s_pressedLayer = SCREEN_LAYER_NONE;
            s_padHeld = false;
            return;
        default:
            return;
    }
    switch (buttons >> MOUSE_RIGHT_SHIFT) {
        case MOUSE_BUTTON_STATE_UP:
            s_pendingNonNavigationRightClick = false;
            if (!g_screenLayers[SCREEN_LAYER_PANEL]->visible) {
                if (g_screenLayers[SCREEN_LAYER_MENU_BAR]->visible) {
                    if (g_cursorPos.y > MENU_BAR_HIDE_Y) {
                        g_screenLayers[SCREEN_LAYER_MENU_BAR]->visible = false;
                    }
                } else if (g_cursorPos.y <= 0) {
                    g_screenLayers[SCREEN_LAYER_MENU_BAR]->visible = true;
                }
            }
            break;
        case MOUSE_BUTTON_STATE_HELD:
            if (GetFrameCount() >= INPUT_DELAY_FRAMES) {
                ReleaseGraphics();
                RestoreCursorClip(&g_savedClipRect);
                PostQuitMessage(0);
                return;
            }
            if (!s_dragMoved && s_rightPressedLayer == SCREEN_LAYER_NAVIGATION) {
                s_padHeld = PadButtonAtPoint(g_cursorPos.x, g_cursorPos.y);
                if (s_padHeld) {
                    RepeatPadMove(false);
                }
            }
            break;
        case MOUSE_BUTTON_STATE_PRESSED:
            s_rightPressedLayer = LayerAtPoint(g_cursorPos.x, g_cursorPos.y);
            if (s_rightPressedLayer == SCREEN_LAYER_NAVIGATION) {
                RepeatPadMove(false);
                if (g_heldPadButton != PAD_RELEASED) {
                    s_padHeld = true;
                }
            } else {
                s_pendingNonNavigationRightClick = true;
            }
            break;
        case MOUSE_BUTTON_STATE_RELEASED:
            if (g_screenLayers[SCREEN_LAYER_PANEL]->visible) {
                g_screenLayers[SCREEN_LAYER_PANEL]->visible = false;
                ClearPanelLayerSurface();
            } else {
                s_rightPressedLayer = SCREEN_LAYER_NONE;
                s_padHeld = false;
            }
            break;
    }
    return;
}

Picture g_titleMenuPicture;

Picture g_iconStagingPicture;

Picture g_cursorPicture;

Picture g_busyCursorPicture;

D3DRECT g_viewClearRect;

Picture g_enemyPictures[ENEMY_PICTURE_COUNT];

Picture g_fightBannerPicture;

Picture g_statusPortraitPicture;

Picture g_centerFieldMessagePicture;

Picture g_leftFieldMessagePicture;

Picture g_rightFieldMessagePicture;

Picture g_effectFramePicture;

Picture g_backdropPicture;

Texture g_npcTexture;

Texture g_stairsDownTexture;

Texture g_darkWallTexture;

Texture g_stairsUpTexture;

Texture g_textBoxTexture;

b32 LoadGraphics(void) {
    i32 i;
    i32 layer;
    b32 failed;

    ClearHandleTable();
    EnsurePictureSurface(&g_scenePicture, 640, 480, 640, 480, BMP_TRANSPARENT_INDEX);
    if (StartGame()) {
        return false;
    }
    if (!CreateGlyphSurface()) {
        return false;
    }
    BuildRoomMesh(&g_roomMesh, ROOM_SPAN, ROOM_SPAN);
    AllocWallMesh(&g_wallMesh);
    BuildQuadMesh(&g_doorMesh);
    EnsurePictureSurface(
        &g_viewCachePicture,
        SCREEN_WIDTH,
        VIEW_HEIGHT,
        SCREEN_WIDTH,
        VIEW_HEIGHT,
        BMP_TRANSPARENT_INDEX
    );
    EnsurePictureSurface(&g_targetPicture, MARK_SIZE, MARK_SIZE, MARK_SIZE, MARK_SIZE, 0);
    LoadPictureFile(&g_targetPicture, "w\\target.bmp");
    EnsurePictureSurface(&g_fightBannerPicture, 224, 48, 224, 48, 0);
    LoadPictureFile(&g_fightBannerPicture, "w\\fight.bmp");
    EnsurePictureSurface(&g_titleMenuPicture, 128, 56, 128, 56, 0);
    EnsurePictureSurface(&g_statusPortraitPicture, 256, 256, 256, 256, 0);
    EnsurePictureSurface(&g_commandBarPicture, 608, 24, 608, 24, 0);
    EnsurePictureSurface(&g_statusPicture, 640, 440, 640, 440, 0);
    EnsurePictureSurface(&g_leftFieldMessagePicture, 176, 16, 176, 16, 0);
    EnsurePictureSurface(&g_centerFieldMessagePicture, 176, 16, 176, 16, 0);
    EnsurePictureSurface(&g_rightFieldMessagePicture, 176, 16, 176, 16, 0);
    EnsurePictureSurface(&g_iconStagingPicture, 24, 16, 24, 16, 0);
    EnsurePictureSurface(&g_backdropPicture, 640, 480, 640, 480, BMP_TRANSPARENT_INDEX);
    EnsurePictureSurface(
        &g_effectFramePicture,
        SCREEN_WIDTH,
        VIEW_HEIGHT,
        SCREEN_WIDTH,
        VIEW_HEIGHT,
        0
    );
    EnsurePictureSurface(&g_whitePicture, SCREEN_WIDTH, VIEW_HEIGHT, SCREEN_WIDTH, VIEW_HEIGHT, 0);
    LoadPictureFile(&g_whitePicture, "w\\white.bmp");
    EnsurePictureSurface(
        &g_mapMarkerPicture,
        WORLD_MAP_MARKER_SIZE,
        WORLD_MAP_MARKER_SIZE,
        WORLD_MAP_MARKER_SIZE,
        WORLD_MAP_MARKER_SIZE,
        0
    );
    DrawResourceBitmap(g_mapMarkerPicture.surface, MARKER_BITMAP_FIRST);
    g_markerColors[WORLD_MAP_MARKER_LIGHT_GREEN].color =
        ReadSurfacePixel16(g_mapMarkerPicture.surface, 0, 0, WORLD_MAP_MARKER_SIZE);
    DrawResourceBitmap(g_mapMarkerPicture.surface, MARKER_BITMAP_FIRST + 1);
    g_markerColors[WORLD_MAP_MARKER_WHITE].color =
        ReadSurfacePixel16(g_mapMarkerPicture.surface, 0, 0, WORLD_MAP_MARKER_SIZE);
    DrawResourceBitmap(g_mapMarkerPicture.surface, MARKER_BITMAP_FIRST + 2);
    g_markerColors[WORLD_MAP_MARKER_RED].color =
        ReadSurfacePixel16(g_mapMarkerPicture.surface, 0, 0, WORLD_MAP_MARKER_SIZE);
    DrawResourceBitmap(g_mapMarkerPicture.surface, MARKER_BITMAP_FIRST + 3);
    g_markerColors[WORLD_MAP_MARKER_DARK_GREEN].color =
        ReadSurfacePixel16(g_mapMarkerPicture.surface, 0, 0, WORLD_MAP_MARKER_SIZE);
    DrawResourceBitmap(g_mapMarkerPicture.surface, MARKER_BITMAP_PARTY);
    EnsurePictureSurface(&g_cursorPicture, 32, 32, 32, 32, 0);
    BlitImage(g_cursorPicture.surface, CURSOR_IMAGE, 0, 0);
    EnsurePictureSurface(&g_busyCursorPicture, 32, 32, 32, 32, 0);
    BlitImage(g_busyCursorPicture.surface, BUSY_CURSOR_IMAGE, 0, 0);
    EnsurePictureSurface(&g_spritePicture, 640, 400, 640, 400, 0);
    for (i = 0; i < ENEMY_PICTURE_COUNT; i++) {
        EnsurePictureSurface(&g_enemyPictures[i], 512, 256, 512, 256, 0);
    }
    LoadTexture(&g_textBoxTexture, "w\\txrtbox.bmp", true);
    LoadTexture(&g_stairsUpTexture, "w\\up.bmp", true);
    LoadTexture(&g_stairsDownTexture, "w\\dn.bmp", true);
    LoadTexture(&g_darkWallTexture, "w\\darkwall.bmp", true);
    LoadTexture(&g_npcTexture, "w\\npc.bmp", true);
    ResetRenderMode();
    failed = false;
    for (layer = 0; layer < SCREEN_LAYER_COUNT; layer++) {
        failed |= CreateScreenLayer(static_cast<i32>(layer));
    }
    if (failed) {
        return false;
    }
    DrawLayerText(
        3,
        24,
        8,
        "\201^28" /* ／28 */,
        TEXT_ATTR_OPAQUE | TEXT_ATTR_FLAG1
            | TEXT_ATTR(TEXT_COLOR_WHITE, TEXT_COLOR_BLACK, TEXT_COLOR_BLACK)
    );
    return true;
}

HINSTANCE g_instance;

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command, int show) {
    if (FindWindow("CLASSSDDSWIN", "DDSWIN")) {
        return 0;
    }
    LoadDisplayConfig(&g_displayConfig);
    if (!LoadDeviceSettings(&g_deviceSettings)) {
        return 0;
    }
    g_deviceType = g_deviceSettings.caps.hardwareOnly == true ? D3D_DEVICE_HAL : D3D_DEVICE_MMX;
    g_instance = instance;
    if (!CreateMainWindow(instance)) {
        return 1;
    }
    ConfineCursor();
    if (!InitDirectX()) {
        ReleaseGraphics();
        MessageBox(
            NULL,
            "\202\143\202\211\202\222\202\205\202\203\202\224\202\167\217\211\212\372\211\273\202"
            "\311\216\270\224\163\202\265\202\334\202\265\202\275\201\102" /* ＤｉｒｅｃｔＸ初期化に失敗しました。 */
            ,
            s_directXErrorCaption,
            MB_ICONEXCLAMATION
        );
        return 2;
    }
    if (!LoadGraphics()) {
        ReleaseGraphics();
        MessageBox(
            NULL,
            "\217\211\212\372\211\273\202\311\216\270\224\163\202\265\202\334\202\265\202\275\201"
            "\102" /* 初期化に失敗しました。 */,
            s_loadErrorCaption,
            MB_ICONEXCLAMATION
        );
        return 3;
    }
    DWORD nextTick = 0;
    for (;;) {
        MSG message;
#ifdef GITEN_COMPAT
        PumpMessages();
#else
        while (PeekMessage(&message, NULL, 0, 0, PM_REMOVE) || !s_appActive) {
            if (message.message == WM_QUIT) {
                exit(0);
            }
            TranslateMessage(&message);
            DispatchMessage(&message);
        }
#endif
        if (timeGetTime() > nextTick) {
            nextTick = timeGetTime() + 1;
            if (g_moveState == MOVE_STATE_NONE && g_fadeMode == SCREEN_FADE_NONE) {
                u8 buttons = PollInput();
                if (StepGame()) {
                    ReleaseGraphics();
                    RestoreCursorClip(&g_savedClipRect);
                    PostQuitMessage(0);
                }
                HandleInput(buttons);
                s_immediateInput = false;
            }
            UpdateLayerPanels();
            RenderFrame();
        }
    }
}
