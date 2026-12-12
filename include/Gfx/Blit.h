#ifndef GITEN_GFX_BLIT_H
#define GITEN_GFX_BLIT_H

#include <Gfx/SpriteBitmap.h>
#include <Gfx/VideoState.h>
#include <Ints.h>

#define SCENE_SPRITE_PREFIX_BYTES 0x110

#define GetSceneSpriteOffsetX(image, flags) (!(flags) ? (image)->offsetX : 79 - (image)->offsetX)

#define GetSceneSpriteOffsetY(image) ((image)->offsetY << 3)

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
);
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
);
void SceneBlitNop(void);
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
);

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
);

void BlitScriptImage(
    VideoViewport* dest,
    u32 image,
    i16 frame,
    i16 x,
    i16 y,
    i16 mode,
    i16 copy,
    i16 option
);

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
);

void PrepareFullSceneSprite(SpriteBitmap* image, i32 imageHandle, i16 x, i16 y, u32 flags);
void PrepareOffsetSceneSprite(SpriteBitmap* image, i32 imageHandle, i16 x, i16 y, u32 flags);
void PrepareViewportSceneSprite(
    SpriteBitmap* image,
    i32 imageHandle,
    i16 x,
    i16 y,
    u32 flags,
    VideoViewport* viewport
);
i16 GetSpriteAlignedX(SpriteBitmap* image, i16 x);
i16 GetSpriteAlignedY(SpriteBitmap* image, i16 y);

#endif
