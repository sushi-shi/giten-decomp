#ifndef GITEN_GFX_TEXTURELOAD_H
#define GITEN_GFX_TEXTURELOAD_H

#include <rva.h>

#include <Game/FieldLayerIndex.h>
#include <Ints.h>

struct BmpFile;

enum {
    ROOM_WALL_SET_COUNT = 16,
    ROOM_WALL_VARIANT_COUNT = 4,
    ROOM_WALL_SET_MASK = 0x0f,
    ROOM_WALL_VARIANT_MASK = 3,
    WALL_TEXTURE_UNLIT = 6,
    WALL_TEXTURE_MAP_OVERRIDE = 10,
    WALL_TEXTURE_KEEP_CURRENT = 0xff
};

#ifdef __cplusplus
extern "C" {
#endif

    b16 LoadEnemyLayerTextures(struct BmpFile* data, i16 layer, i32 size);
    void LoadEnemyLayerFallbackPictures(struct BmpFile* data, i16 layer, i32 size);
    void LoadObjectTexture(void* image, i16 slot);
    void ReleaseObjectTextures(void);

    void LoadRoomWallTexture(i16 wallSet, i16 variant);

#ifdef __cplusplus
}
#endif

#endif
