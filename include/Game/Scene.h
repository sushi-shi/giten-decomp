#ifndef GITEN_GAME_SCENE_H
#define GITEN_GAME_SCENE_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/StateStack.h>
#include <Ints.h>

enum {
    SCENE_CELL_BYTE_COUNT = 16
};

enum {
    SCENE_CELL_EVENT_SCRIPT_OFFSET = 7,
    SCENE_CELL_EVENT_ENTRY_OFFSET = 8,
    SCENE_CELL_FADE_SCRIPT_OFFSET = 5,
    SCENE_CELL_FADE_ENTRY_OFFSET = 6
};

extern u8 g_sceneVideoState[16];
typedef enum CellScenePhase {
    CELL_SCENE_PREPARE = 0,
    CELL_SCENE_RUN_SCRIPT = 1,
    CELL_SCENE_WAIT_INPUT = 2,
    CELL_SCENE_FADE_OUT = 3,
    CELL_SCENE_RETURN_FIELD = 4
} CellScenePhase;

b16 RunCellScene(void);
typedef enum FieldTextScenePhase {
    FIELD_TEXT_SCENE_START = 0,
    FIELD_TEXT_SCENE_RETURN_FIELD = 1
} FieldTextScenePhase;

b16 RunFieldTextScene(void);
typedef enum FrozenFieldScenePhase {
    FROZEN_FIELD_SCENE_START = 0,
    FROZEN_FIELD_SCENE_RETURN_FIELD = 1
} FrozenFieldScenePhase;

b16 RunFrozenFieldScene(void);
typedef enum PictureTransitionPhase {
    PICTURE_TRANSITION_FADE_OUT = 0,
    PICTURE_TRANSITION_SHOW_PICTURE = 1,
    PICTURE_TRANSITION_RUN_SCRIPT = 2,
    PICTURE_TRANSITION_RETURN_FIELD = 3
} PictureTransitionPhase;

b16 RunPictureTransition(void);
typedef enum BackgroundScenePhase {
    BACKGROUND_SCENE_PREPARE = 0,
    BACKGROUND_SCENE_RUN_SCRIPT = 1,
    BACKGROUND_SCENE_WAIT_INPUT = 2,
    BACKGROUND_SCENE_FADE_OUT = 3,
    BACKGROUND_SCENE_RESTORE = 4
} BackgroundScenePhase;

b16 RunBackgroundScene(void);
void FreeSceneSprites(void);
void LoadSceneSprites(void);
void PlaceSceneSprites(void);
void SetSceneScript(i16 script, i16 entry);

static __inline void PushFieldTextScene(i16 script, i16 entry) {
    SetSceneScript(script, entry);
    PushGameState(GAME_STATE_FIELD_TEXT_SCENE);
}

void SetSceneScriptFromCell(i16 scriptOffset, i16 entryOffset);

struct CellHead;

void SetSceneCell(const void* cell);

u8* GetSceneCell(u8* out);

void SetCellScript(u8* script);

void SwapSceneCellParams(void);
i16 GetSceneCellKind(void);

u32 GetSceneEntry(i16 index);

extern i32 g_sceneFrameSaves[32];
extern u8 g_sceneFrameIds[32][2];
extern i16 g_sceneFramePositions[32][2];
void RestoreSceneFrame(i16 slot);
void DrawSceneFrame(i16 image, i16 slot, i16 frame, i16 x, i16 y, i16 mode);

#endif
