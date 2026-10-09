#ifndef GITEN_GFX_TEXTURELOAD_H
#define GITEN_GFX_TEXTURELOAD_H

#include <rva.h>

#include <Game/FieldLayerIndex.h>
#include <Ints.h>

struct BmpFile;

// Selectors remain open scalars: masking and exact-word tests differ.
GZ_ENUM_CONST_BEGIN(RoomWallTextureConstants)
    ROOM_WALL_SET_COUNT = 16,
    ROOM_WALL_VARIANT_COUNT = 4,
    ROOM_WALL_SET_MASK = 0x0f,
    ROOM_WALL_VARIANT_MASK = 3,
    WALL_TEXTURE_UNLIT = 6,
    WALL_TEXTURE_MAP_OVERRIDE = 10,
    WALL_TEXTURE_KEEP_CURRENT = 0xff
GZ_ENUM_CONST_END(RoomWallTextureConstants)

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

    RVA_DECL(0x00057e80)
    void LoadRoomWallTexture(i16 wallSet, i16 variant);

#ifdef __cplusplus
}
#endif

#endif // GITEN_GFX_TEXTURELOAD_H
