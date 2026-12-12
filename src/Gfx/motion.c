#include <rva.h>

#include <File/DataFile.h>
#include <File/DataFileKind.h>
#include <Game/FieldSight.h>
#include <Game/PlayTime.h>
#include <Game/ScreenEffect.h>
#include <Game/WaitLoop.h>
#include <Gfx/Background.h>
#include <Gfx/EffectDraw.h>
#include <Gfx/Motion.h>
#include <Gfx/Shot.h>
#include <Gfx/Vram.h>
#include <Gfx/VramAccess.h>
#include <Input/Mouse.h>
#include <Input/MouseClickState.h>
#include <Math/Vec3.h>
#include <Mem/Alloc.h>
#include <Sound/Sound.h>
#include <Util/Range.h>

#include <stddef.h>

#define MOTION_UNPROJECT_DEPTH 731
#define MOTION_STEP_SCALE_DIVISOR 16384
#define EFFECT_FRAME_SPRITE_LIMIT 32
#define EFFECT_IMAGE_SET_FILE_ID_SHIFT 4
#define EFFECT_IMAGE_FILE_ID_BASE 0x6000
#define EFFECT_RECORD_ID_BASE 0x600
#define EFFECT_RECORD_FILE_ID_STRIDE 16
#define EFFECT_FRAME_DEPTH_ORIGIN 56
#define EFFECT_FRAME_DEPTH_INTERVAL 450
#define EFFECT_FRAME_INDEX_STRIDE 2
#define EFFECT_FRAME_FALLBACK_INDEX 2

static i16 s_sceneInputFirst = 0;

static i16 s_sceneInputSecond = 0;

static i16 s_sceneFlags = 0;

static i16 s_displayPage = 0;

static i16 s_sceneInputPending = 0;

MotionFile g_motionFile = {0};

static i32 s_legacyEffectStateValue = 0;

static EffectSlot s_effectSlots[EFFECT_SLOTS] = {0};

MotionTable g_loadedMotionTable = {0};

static i32 s_legacyImageSetStateValue = 0;

static EffectImageSet s_imageSets[EFFECT_IMAGE_SETS] = {0};

static EffectPalette s_paletteData[64] = {0};

static i16 s_currentImageSetSlot = 0;

static b16 s_effectSkipping = false;

static i16 s_paletteRefs = 0;

static i16 s_motionDelay = 0;

static i16 s_motionCountdown = 0;

static i16 s_effectDelay = 0;

static EffectPalette* s_palettes = NULL;

static u8* s_effectScriptBase = NULL;

static MotionPath* s_motionPath = NULL;

static EffectCommand* s_effectScript = NULL;

static MotionTable* s_motionTable = NULL;

static u16 s_motionStep = 0;

static i16 s_currentEffectSlot = EFFECT_ID_NONE;

static i16 s_motionScale = 1;

void OrSceneFlags(i32 bits) {
    s_sceneFlags |= bits;
}

void ResetSceneInput(void) {
    ResetPlayTime();
    InitCheckerPatterns();
    g_mouseLeftClick = MOUSE_CLICK_NONE;
    g_mouseRightClick = MOUSE_CLICK_NONE;
    s_sceneInputPending = 0;
    s_sceneInputFirst = 0;
    s_sceneInputSecond = 0;
    OrSceneFlags(0);
}

void SkipLegacySceneInputHook(void) {}

b16 PollIdle(i16 mode, i16 frames) {
    return false;
}

i16 GetSceneFlags(void) {
    return s_sceneFlags;
}

void RequestPaletteRefresh(void) {}

void WaitPaletteRefresh(void) {}

void SkipLegacyPaletteRefresh(void) {}

void SkipLegacyPaletteWait(void) {}

void SkipLegacyMotionReset(void) {}

void LoadMotionTable(FILE* file) {
    u16 index;
    s_motionTable = &g_loadedMotionTable;
    ReadRawBlock(file, &g_motionFile);
    s_motionTable->count = g_motionFile.table.count;
    for (index = 0; index < g_motionFile.table.count; ++index) {
        void* path = g_motionFile.bytes + g_motionFile.table.offsets[index];
        s_motionTable->paths[index] = path;
    }
}

void StartMotion(i16 index, i16 delay, i16 scale) {
    s_motionPath = s_motionTable->paths[index];
    s_motionScale = scale;
    s_motionStep = 0;
    s_motionDelay = delay;
    s_motionCountdown = delay;
}

static __inline void AdvanceMotionStep(void) {
    if (++s_motionStep >= s_motionPath->count) {
        s_motionStep = 0;
    }
}

b16 StepMotion(i16 frameCountdown) {
    if (s_motionDelay == 0 && frameCountdown == 0) {
        AdvanceMotionStep();
        return true;
    }
    if (--s_motionCountdown <= 0) {
        s_motionCountdown = s_motionDelay;
        AdvanceMotionStep();
        return true;
    }
    return false;
}

void MotionPoint(i16 x, i16 y, Vec3* out) {
    ShotRelativePoint(x, y, MOTION_UNPROJECT_DEPTH, out);
    out->x += GetMotionPathStep(s_motionPath, s_motionStep)->x * s_motionScale
              / MOTION_STEP_SCALE_DIVISOR;
    out->y += GetMotionPathStep(s_motionPath, s_motionStep)->y * s_motionScale
              / MOTION_STEP_SCALE_DIVISOR;
}

i32 LimitEffectFrameSpriteCount(i16 count) {
    if (count > EFFECT_FRAME_SPRITE_LIMIT) {
        return EFFECT_FRAME_SPRITE_LIMIT;
    }
    return count;
}

static __inline EffectSprite* GetEffectFrameEnd(EffectCommand* command) {
    return &command->frame.sprites[command->frame.count];
}

void StartEffectScript(u8* base, u16 offset) {
    void* command;
    s_effectScriptBase = base;
    command = OffsetBy(base, offset);
    s_effectScript = command;
    s_effectDelay = 0;
}

EffectCommand* StepEffectScript(void) {
    i16 result;
    i16 count;
    i16 i;
    void* next;
    StepMotion(--s_effectDelay);
    if (s_effectDelay > 0) {
        return s_effectScript;
    }
    while ((result = ExecuteEffectCommand()) < EFFECT_COMMAND_FRAME) {
        if (result == EFFECT_COMMAND_END) {
            return s_effectScript;
        }
    }
    s_effectDelay = s_effectScript->frame.delay;
    count = LimitEffectFrameSpriteCount(s_effectScript->frame.count);
    ClearEffectLayer(0);
    for (i = 0; i < count; i++) {
        DrawProjectedEffectSprite(
            s_effectScript->frame.sprites[i].image,
            s_effectScript->frame.sprites[i].x,
            s_effectScript->frame.sprites[i].y
        );
    }
    next = GetEffectFrameEnd(s_effectScript);
    s_effectScript = next;
    return s_effectScript;
}

i16 ExecuteEffectCommand(void) {
    void* next;
    switch (s_effectScript->opcode) {
        case EFFECT_JUMP:
            if (!s_effectScript->jump.offset) {
                s_effectScript = NULL;
                return EFFECT_COMMAND_END;
            }
            next = OffsetBy(s_effectScriptBase, s_effectScript->jump.offset);
            s_effectScript = next;
            return EFFECT_COMMAND_ADVANCE;
        case EFFECT_PALETTE:
            SetEffectPalette(s_effectScript->parameter.value);
            break;
        case EFFECT_SOUND:
            PlaySoundEffect(MapEffectSoundId(s_effectScript->parameter.value));
            break;
        default:
            return EFFECT_COMMAND_FRAME;
    }
    next = &s_effectScript->parameter + 1;
    s_effectScript = next;
    return EFFECT_COMMAND_ADVANCE;
}

void StopEffectScript(void) {
    s_effectScript = NULL;
}

EffectCommand* GetEffectScript(void) {
    return s_effectScript;
}

EffectCommand* StepScreenEffectScript(void) {
    i16 result;
    i16 count;
    i16 i;
    void* next;
    struct BmpFile* image;
    if (--s_effectDelay > 0) {
        return s_effectScript;
    }
    while ((result = ExecuteEffectCommand()) < EFFECT_COMMAND_FRAME) {
        if (result == EFFECT_COMMAND_END) {
            return s_effectScript;
        }
    }
    s_effectDelay = s_effectScript->frame.delay;
    count = LimitEffectFrameSpriteCount(s_effectScript->frame.count);
    ClearEffectLayer(1);
    image = GetScreenEffectImage();
    if (image) {
        for (i = 0; i < count; i++) {
            DrawScreenEffectSprite(
                image,
                s_effectScript->frame.sprites[i].image,
                s_effectScript->frame.sprites[i].x,
                s_effectScript->frame.sprites[i].y
            );
        }
    }
    next = GetEffectFrameEnd(s_effectScript);
    s_effectScript = next;
    return s_effectScript;
}

i32 GetLegacyEffectStateValue(void) {
    return s_legacyEffectStateValue;
}

i32 GetLegacyImageSetStateValue(void) {
    return s_legacyImageSetStateValue;
}

void InitEffectImageSets(void) {
    i16 i;
    i16 frame;
    for (i = 0; i < EFFECT_IMAGE_SETS; i++) {
        s_imageSets[i].id = EFFECT_ID_NONE;
        for (frame = 0; frame < EFFECT_FRAMES; frame++) {
            s_imageSets[i].frames[frame].size = 0;
            s_imageSets[i].frames[frame].image = NULL;
        }
    }
    s_currentImageSetSlot = EFFECT_ID_NONE;
}

b16 ExchangeEffectSkipping(b16 skipping) {
    b16 old = s_effectSkipping;
    s_effectSkipping = skipping;
    return old;
}

i16 FindEffectImageSet(i16 id) {
    i16 i;
    for (i = 0; i < EFFECT_IMAGE_SETS; i++) {
        if (s_imageSets[i].id == id) {
            return i;
        }
    }
    return EFFECT_ID_NONE;
}

void LoadEffectImageSet(i16 slot, i16 id) {
    ImageRequest request;
    i16 frame;
    s_imageSets[slot].id = id;
    id <<= EFFECT_IMAGE_SET_FILE_ID_SHIFT;
    for (frame = 0; frame < EFFECT_FRAMES; frame++) {
        request.file = frame + id + EFFECT_IMAGE_FILE_ID_BASE;
        request.variant = 0;
        request.flags = 2;
        s_imageSets[slot].frames[frame].image =
            LoadImageDataWithSize(&request, &s_imageSets[slot].frames[frame].size);
    }
}

void FreeEffectImageSet(i16 slot) {
    i16 frame;
    for (frame = EFFECT_FRAMES - 1; frame >= 0; frame--) {
        s_imageSets[slot].frames[frame].image =
            FreeImageFile(s_imageSets[slot].frames[frame].image);
    }
    ClearEffectLayer(0);
    s_imageSets[slot].id = EFFECT_ID_NONE;
}

i16 AcquireEffectImageSet(i16 id) {
    EffectImageSet swap;
    i16 slot = FindEffectImageSet(id);
    if (slot > 0) {
        swap = s_imageSets[slot];
        s_imageSets[slot] = s_imageSets[slot - 1];
        s_imageSets[slot - 1] = swap;
        slot--;
    } else if (slot < 0) {
        slot = FindEffectImageSet(EFFECT_ID_NONE);
        if (slot == EFFECT_ID_NONE) {
            slot = 0;
            FreeEffectImageSet(slot);
        }
        LoadEffectImageSet(slot, id);
    }
    s_currentImageSetSlot = slot;
    return slot;
}

i16 ProjectEffectFrame(i16 x, i16 y, i16* screenX, i16* screenY) {
    Vec3 point;
    ScreenPoint screen;
    i16 frame;
    MotionPoint(x, y, &point);
    screen = ProjectPoint(point.x, point.y, point.z);
    *screenX = screen.x;
    *screenY = screen.y;
    frame = (i16)(point.z - EFFECT_FRAME_DEPTH_ORIGIN) / EFFECT_FRAME_DEPTH_INTERVAL;
    if (frame < 0) {
        frame = 0;
    }
    frame *= EFFECT_FRAME_INDEX_STRIDE;
    if (frame > EFFECT_FRAMES - 1) {
        frame = EFFECT_FRAMES - 1;
    } else if (frame < EFFECT_FRAME_FALLBACK_INDEX
               && s_imageSets[s_currentImageSetSlot].frames[frame].image == NULL) {
        frame = EFFECT_FRAME_FALLBACK_INDEX;
    }
    return frame;
}

struct BmpFile* GetEffectFrame(i32* size, i16 frame) {
    *size = s_imageSets[s_currentImageSetSlot].frames[frame].size;
    return s_imageSets[s_currentImageSetSlot].frames[frame].image;
}

i32 GetEffectImageSetFileIdOffset(void) {
    return s_imageSets[s_currentImageSetSlot].id << EFFECT_IMAGE_SET_FILE_ID_SHIFT;
}

void InitEffectSlots(void) {
    i16 i;
    for (i = 0; i < EFFECT_SLOTS; i++) {
        s_effectSlots[i].record = NULL;
        s_effectSlots[i].id = EFFECT_ID_NONE;
    }
}

i16 FindEffectSlot(i16 id) {
    i16 i;
    for (i = 0; i < EFFECT_SLOTS; i++) {
        if (s_effectSlots[i].id == id) {
            return i;
        }
    }
    return EFFECT_ID_NONE;
}

void LoadEffectRecord(i16 slot, i16 id) {
    FILE* fp;
    s_effectSlots[slot].id = id;
    fp = OpenDataFile(
        (id + EFFECT_RECORD_ID_BASE) * EFFECT_RECORD_FILE_ID_STRIDE,
        DATA_FILE_EFFECT,
        0
    );
    s_effectSlots[slot].record = ReadRawAlloc(fp);
    CloseDataFile(fp);
}

void FreeEffectRecord(i16 slot) {
    s_effectSlots[slot].record = FreeBlock(s_effectSlots[slot].record);
    s_effectSlots[slot].id = EFFECT_ID_NONE;
}

i16 AcquireEffectRecord(i16 id) {
    EffectSlot swap;
    i16 slot = FindEffectSlot(id);
    if (slot > 0) {
        swap = s_effectSlots[slot];
        s_effectSlots[slot] = s_effectSlots[slot - 1];
        s_effectSlots[slot - 1] = swap;
        slot--;
    } else if (slot < 0) {
        slot = FindEffectSlot(EFFECT_ID_NONE);
        if (slot == EFFECT_ID_NONE) {
            slot = 0;
            FreeEffectRecord(slot);
        }
        LoadEffectRecord(slot, id);
    }
    s_currentEffectSlot = slot;
    return slot;
}

u16 StartEffect(i16 id, i16 depthDistance) {
    EffectRecord* record = s_effectSlots[AcquireEffectRecord(id)].record;
    AcquireEffectImageSet(record->imageSet);
    SetEffectPalette(record->palette);
    StartShot(record->shotKind, depthDistance, record->shotHeight);
    StartMotion(record->motion, record->motionDelay, record->motionScale);
    StartEffectScript((u8*)record, record->script);
    return record->closingScript;
}

void CloseEffect(void) {
    EffectRecord* record = s_effectSlots[s_currentEffectSlot].record;
    StartEffectScript((u8*)record, record->closingScript);
    StartMotion(0, 0, 0);
    StopShot();
}

void LoadEffectPalettes(FILE* fp) {
    ReadRawBlock(fp, s_paletteData);
    s_palettes = s_paletteData;
    ApplyEffectPalette(&s_palettes[0]);
}

void ReleaseEffectPalette(void) {
    if (s_paletteRefs > 0) {
        ReleasePaletteEntry(EFFECT_PALETTE_FIRST);
        ReleasePaletteEntry(EFFECT_PALETTE_FIRST + 1);
        s_paletteRefs--;
    }
}

i16 SetEffectPalette(i16 index) {
    ReleaseEffectPalette();
    ApplyEffectPalette(&s_palettes[index]);
    s_paletteRefs++;
    return index;
}

void ReleaseEffectPalettes(void) {
    while (s_paletteRefs > 0) {
        ReleaseEffectPalette();
    }
}
