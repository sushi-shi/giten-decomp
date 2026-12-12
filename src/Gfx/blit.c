#include <rva.h>

#include <Gfx/Blit.h>
#include <Mem/Handle.h>

#include <string.h>

static i16 s_quadCellSprite[] = {0, 0, 2, 2, 1, 2, 3, 4};

static u32 s_vramPlaneSegments[] = {0xa800, 0xb000, 0xb800, 0xe000};

static u8 s_sceneSpritePrefix[SCENE_SPRITE_PREFIX_BYTES];

void CopySceneSpritePrefix(
    SpriteBitmap* image,
    i32 imageHandle,
    i16 x,
    i16 y,
    i16 originX,
    i16 originY,
    i16 clipLeft,
    i16 clipTop,
    i16 clipRight,
    i16 clipBottom,
    u32 flags
) {
    memcpy(s_sceneSpritePrefix, HandleReadPtr(imageHandle), sizeof(s_sceneSpritePrefix));
}

void PrepareFullSceneSprite(SpriteBitmap* image, i32 imageHandle, i16 x, i16 y, u32 flags) {
    CopySceneSpritePrefix(image, imageHandle, x, y, 0, 0, 0, 0, 79, 399, flags);
}

void PrepareOffsetSceneSprite(SpriteBitmap* image, i32 imageHandle, i16 x, i16 y, u32 flags) {
    PrepareFullSceneSprite(
        image,
        imageHandle,
        x + GetSceneSpriteOffsetX(image, flags),
        y + GetSceneSpriteOffsetY(image),
        flags
    );
}

void SkipOffsetSceneSprite(void) {}

void SkipViewportSceneSprite(void) {}

void PrepareViewportSceneSprite(
    SpriteBitmap* image,
    i32 imageHandle,
    i16 x,
    i16 y,
    u32 flags,
    VideoViewport* viewport
) {
    CopySceneSpritePrefix(
        image,
        imageHandle,
        x + GetSceneSpriteOffsetX(image, flags),
        y + GetSceneSpriteOffsetY(image),
        viewport->screenLeft,
        viewport->screenTop,
        viewport->clipLeft,
        viewport->clipTop,
        viewport->clipRight,
        viewport->clipBottom,
        flags
    );
}

void BlitSceneSprite(
    SpriteBitmap* image,
    i32 imageHandle,
    i16 x,
    i16 y,
    i16 originX,
    i16 originY,
    i16 clipLeft,
    i16 clipTop,
    i16 clipRight,
    i16 clipBottom,
    u32 flags
) {
    CopySceneSpritePrefix(
        image,
        imageHandle,
        x,
        y,
        originX,
        originY,
        clipLeft,
        clipTop,
        clipRight,
        clipBottom,
        flags
    );
}

void SceneBlitNop(void) {}

void BlitObjectSprite(
    SpriteBitmap* image,
    i32 imageHandle,
    i16 x,
    i16 y,
    i16 originX,
    i16 originY,
    i16 clipLeft,
    i16 clipTop,
    i16 clipRight,
    i16 clipBottom,
    u32 flags,
    i16 offsetX,
    i16 offsetY
) {}

b16 TestSceneSpritePixel(
    i32 imageHandle,
    SpriteBitmap* image,
    i16 x,
    i16 y,
    u32 flags,
    i16 offsetX,
    i16 offsetY,
    i16 pointX,
    i16 pointY
) {
    return false;
}

i32 DrawImageFrame(
    VideoViewport* dest,
    u32 image,
    i16 frame,
    i16 a,
    i16 b,
    i16 c,
    i16 d,
    i16 e,
    i16 f
) {
    return 0;
}

i16 GetSpriteAlignedX(SpriteBitmap* image, i16 x) {
    return image->offsetX - image->width + x;
}

i16 GetSpriteAlignedY(SpriteBitmap* image, i16 y) {
    return image->offsetY - image->height + y;
}

b32 GetLegacySpriteTestResult(void) {
    return false;
}

b32 GetLegacyImageDrawResult(void) {
    return false;
}

void SkipLegacyImageTransfer(void) {}

void SkipLegacyScriptBlit(void) {}

void BlitScriptImage(
    VideoViewport* dest,
    u32 image,
    i16 frame,
    i16 x,
    i16 y,
    i16 mode,
    i16 copy,
    i16 option
) {}
