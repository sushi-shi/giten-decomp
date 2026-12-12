#ifndef GITEN_GFX_MOTION_H
#define GITEN_GFX_MOTION_H

#include <Enums.h>
#include <Gfx/EffectImageCode.h>
#include <Gfx/Vram.h>
#include <Ints.h>
#include <Math/Vec3.h>

#include <stdio.h>

// clang-format off
typedef enum EffectOpcode {
    EFFECT_SOUND = 0xfd,
    EFFECT_PALETTE = 0xfe,
    EFFECT_JUMP = 0xff
} EffectOpcode;
// clang-format on

typedef enum EffectCommandResult {
    EFFECT_COMMAND_ADVANCE = -1,
    EFFECT_COMMAND_END = 0,
    EFFECT_COMMAND_FRAME = 1
} EffectCommandResult;

typedef struct EffectSprite {
    EffectImageCode image;
    i16 x;
    i16 y;
} EffectSprite;

// clang-format off
typedef enum EffectImageSetFileIdOffset {
    EFFECT_IMAGE_LATERAL_ADJUST = 0x100
} EffectImageSetFileIdOffset;
// clang-format on

typedef struct EffectFrameCommand {
    u8 delay;
    u8 count;
    EffectSprite sprites[1];
} EffectFrameCommand;

typedef struct EffectJumpCommand {
    u8 opcode;
    u16 offset;
} EffectJumpCommand;

typedef struct EffectParameterCommand {
    u8 opcode;
    u8 value;
} EffectParameterCommand;

typedef union EffectCommand {
    u8 opcode;
    EffectFrameCommand frame;
    EffectJumpCommand jump;
    EffectParameterCommand parameter;
} EffectCommand;

typedef struct MotionStep {
    i16 x;
    i16 y;
} MotionStep;

typedef struct MotionPath {
    u16 count;
    MotionStep steps[1];
} MotionPath;

static __inline MotionStep* GetMotionPathStep(MotionPath* path, u16 index) {
    return &path->steps[index];
}

typedef struct MotionTable {
    u16 count;
    MotionPath* paths[7];
} MotionTable;

typedef union MotionFile {
    struct {
        u16 count;
        u16 offsets[1];
    } table;
    u8 bytes[16];
} MotionFile;

extern MotionFile g_motionFile;
extern MotionTable g_loadedMotionTable;

#define EFFECT_SLOTS 1
#define EFFECT_IMAGE_SETS 1
#define EFFECT_ID_NONE (-1)
#define EFFECT_FRAMES 7

typedef struct EffectRecord {
    u8 pad00[4];
    i16 palette;
    u16 script;
    u16 closingScript;
    u8 pad0a[2];
    i16 shotHeight;
    u8 pad0e[2];
    i16 shotKind;
    i16 motion;
    i16 motionDelay;
    i16 motionScale;
    i16 imageSet;
} EffectRecord;

typedef struct EffectSlot {
    i16 id;
    EffectRecord* record;
} EffectSlot;

struct BmpFile;

typedef struct EffectFrame {
    i32 size;
    struct BmpFile* image;
} EffectFrame;

typedef struct EffectImageSet {
    i16 id;
    EffectFrame frames[10];
} EffectImageSet;

typedef struct EffectPalette {
    i16 colors[EFFECT_PALETTE_COUNT];
} EffectPalette;

#define ApplyEffectPalette(palette)                                                                \
    (SetAndRetainPaletteEntry(EFFECT_PALETTE_FIRST, (palette)->colors[0]),                         \
     SetAndRetainPaletteEntry(EFFECT_PALETTE_FIRST + 1, (palette)->colors[1]))

void OrSceneFlags(i32 bits);
i16 GetSceneFlags(void);
void StartMotion(i16 index, i16 delay, i16 scale);
b16 StepMotion(i16 frameCountdown);
void MotionPoint(i16 x, i16 y, Vec3* out);
i32 LimitEffectFrameSpriteCount(i16 count);
void StartEffectScript(u8* base, u16 offset);
void StopEffectScript(void);
EffectCommand* GetEffectScript(void);
EffectCommand* StepEffectScript(void);
EffectCommand* StepScreenEffectScript(void);
i16 ExecuteEffectCommand(void);

void InitEffectImageSets(void);
b16 ExchangeEffectSkipping(b16 skipping);
i16 FindEffectImageSet(i16 id);
void LoadEffectImageSet(i16 slot, i16 id);
void FreeEffectImageSet(i16 slot);
i16 AcquireEffectImageSet(i16 id);
i16 ProjectEffectFrame(i16 x, i16 y, i16* screenX, i16* screenY);
struct BmpFile* GetEffectFrame(i32* size, i16 frame);
i32 GetEffectImageSetFileIdOffset(void);
void InitEffectSlots(void);
i16 FindEffectSlot(i16 id);
void LoadEffectRecord(i16 slot, i16 id);
void FreeEffectRecord(i16 slot);
i16 AcquireEffectRecord(i16 id);
u16 StartEffect(i16 id, i16 depthDistance);
void CloseEffect(void);
void LoadEffectPalettes(FILE* fp);
void ReleaseEffectPalette(void);
i16 SetEffectPalette(i16 index);
void ReleaseEffectPalettes(void);

void ResetSceneInput(void);

void LoadMotionTable(FILE* fp);

#endif
