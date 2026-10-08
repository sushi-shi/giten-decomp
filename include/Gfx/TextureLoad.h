#ifndef GITEN_GFX_TEXTURELOAD_H
#define GITEN_GFX_TEXTURELOAD_H

#include <Game/FieldLayerIndex.h>
#include <Ints.h>

struct BmpFile;

#ifdef __cplusplus
extern "C" {
#endif

    b16 LoadEnemyLayerTextures(
        struct BmpFile* data,
        GZ_ENUM_PARAM(FieldLayerIndex, i16) layer,
        i32 size
    );
    void LoadEnemyLayerFallbackPictures(
        struct BmpFile* data,
        GZ_ENUM_PARAM(FieldLayerIndex, i16) layer,
        i32 size
    );
    void LoadObjectTexture(void* image, i16 slot);
    void ReleaseObjectTextures(void);

#ifdef __cplusplus
}
#endif

#endif // GITEN_GFX_TEXTURELOAD_H
