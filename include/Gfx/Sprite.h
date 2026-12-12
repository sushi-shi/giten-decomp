#ifndef GITEN_GFX_SPRITE_H
#define GITEN_GFX_SPRITE_H

#include <rva.h>

#include <EnumDomain.h>
#include <Enums.h>
#include <Gfx/Picture.h>
#include <Ints.h>

// clang-format off
typedef enum SpriteLayerMode {
    SPRITE_LAYERS_ALL = 0,
    SPRITE_LAYERS_PARTY_AND_TEXT = 1
} SpriteLayerMode;

typedef enum SpriteImageVariant {
    SPRITE_IMAGE_HALF_SIZE = 4
} SpriteImageVariant;

typedef enum SpriteCompositeImage {
    SPRITE_IMAGE_CACHED_BACKDROP = 0x4019,
    SPRITE_IMAGE_INSET_EXCLUSIVE_BEGIN = 0x401d,
    SPRITE_IMAGE_INSET_END = 0x4020,
    SPRITE_IMAGE_CLEAR_BACKDROP = 0x409a,
    SPRITE_IMAGE_CACHED_OVERLAY = 0x409b
} SpriteCompositeImage;
// clang-format on

#define SPRITE_GROUP_COUNT 32
#define SPRITE_FRAME_COUNT 16
#define SPRITE_SLOT_COUNT 32
#define SPRITE_UNPLACED (-1)

#define IsSpriteFrameIndexOutOfRange(group, frame)                                                 \
    ((group) < 0 || (group) > SPRITE_GROUP_COUNT - 1 || (frame) < 0                                \
     || (frame) > SPRITE_FRAME_COUNT - 1)

typedef struct SpriteSlot {
    i16 group;
    i16 frame;
    i16 x;
    i16 y;
} SpriteSlot;

#define GetSpriteSlot(index) (&g_spriteSlots[(index)])

#define GetSpriteSlotGroup(slot) ((slot)->group)

#define GetSpriteSlotFrame(slot) ((slot)->frame)

#define GetSpriteSlotX(slot) ((slot)->x)

#define GetSpriteSlotY(slot) ((slot)->y)

#define SetSpriteSlotFrame(slot, value) ((slot)->frame = (value))

#define GetSpriteFramePicture(group, frame) (&g_spriteImages[(group)][(frame)])

#define GetSpriteSlotPicture(slot)                                                                 \
    GetSpriteFramePicture(GetSpriteSlotGroup(slot), GetSpriteSlotFrame(slot))

struct BmpFile;

#ifdef __cplusplus
extern "C" {
#endif

    extern Picture g_spriteImages[SPRITE_GROUP_COUNT][SPRITE_FRAME_COUNT];
    extern SpriteSlot g_spriteSlots[SPRITE_SLOT_COUNT];
    extern i16 g_spriteOrder[SPRITE_SLOT_COUNT];

    void LoadSpriteImage(i16 slot, i16 image, i16 arg);

    void LoadSpriteFrames(struct BmpFile* data, i16 slot, i16 image, i32 size);

    void ResetSprites(i16 mode);
    i16 GetSpriteMode(void);

    void UnplaceAllSprites(void);

    void UnplaceSprite(i16 slot);

    void PlaceSprite(i16 id, i16 slot, i16 frame, i16 x, i16 y);

    b16 IsSpriteFrameLoaded(i16 slot, i16 frame);

    b16 IsSpritePlaced(i16 slot);

#ifdef __cplusplus
}
#endif

#endif
