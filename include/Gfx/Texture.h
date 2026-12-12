#ifndef GITEN_GFX_TEXTURE_H
#define GITEN_GFX_TEXTURE_H

#include <Enums.h>
#include <Gfx/Bitmap.h>
#include <Gfx/TextureLoad.h>
#include <Ints.h>
#include <Platform/Com.h>
#include <Platform/Direct3D.h>

// clang-format off
typedef enum TextureShade {
    TEXTURE_SHADE_NORMAL = 0,
    TEXTURE_SHADE_DARK = 1,
    TEXTURE_SHADE_LIT = 2,
    TEXTURE_SHADE_COUNT = 3
} TextureShade;
// clang-format on

typedef struct Texture {
    PALETTEENTRY palette[BMP_PALETTE_COLOR_COUNT];
    i32 width;
    LPDIRECTDRAWSURFACE sourceSurface;
    LPDIRECT3DTEXTURE2 source;
    LPDIRECTDRAWSURFACE surface;
    LPDIRECT3DTEXTURE2 texture;
    LPDIRECTDRAWPALETTE ddPalette;
    D3DTEXTUREHANDLE handle;
    LPDIRECT3DMATERIAL2 materials[TEXTURE_SHADE_COUNT];
    D3DMATERIALHANDLE materialHandles[TEXTURE_SHADE_COUNT];
    DWORD colorKey;
    BmpFile* image;
    u16 bottomMargin;
} Texture;

#define GetTextureBottomMargin(texture) ((texture)->bottomMargin)

#define GetTextureHandle(texture) ((texture)->handle)

#define HasTextureHandle(texture) (GetTextureHandle(texture) != 0)

#define GetTextureMaterialHandle(texture, shade) ((texture)->materialHandles[shade])

#define ReleaseTextureSurfaces(value)                                                              \
    do {                                                                                           \
        ReleaseComObject((value)->ddPalette);                                                      \
        ReleaseComObject((value)->texture);                                                        \
        ReleaseComObject((value)->surface);                                                        \
        ReleaseComObject((value)->source);                                                         \
        ReleaseComObject((value)->sourceSurface);                                                  \
        (value)->handle = 0;                                                                       \
    } while (0)

#define ENEMY_TEXTURE_FRAMES 5
#define OBJECT_TEXTURE_COUNT 6

#ifdef __cplusplus
extern "C" {
#endif

    extern Texture g_textBoxTexture;
    extern Texture g_stairsUpTexture;
    extern Texture g_stairsDownTexture;
    extern Texture g_darkWallTexture;
    extern Texture g_npcTexture;
    extern Texture g_roomTexture;
    extern Texture g_enemyTextures[FIELD_LAYER_COUNT][ENEMY_TEXTURE_FRAMES];
    extern Texture g_objectTextures[OBJECT_TEXTURE_COUNT];

    BmpFile* CacheTextureBitmap(Texture* texture, const char* bitmapOrPath, b32 fromFile);
    b32 LoadTexture(Texture* texture, const char* bitmapOrPath, b32 fromFile);
    void ReleaseTexture(Texture* texture);
    void RestoreTexture(Texture* texture);
    void CreateTextureShadeMaterial(Texture* texture, TextureShade shade);

#ifdef __cplusplus
}
#endif

#define SelectNpcBillboardTexture(texture, slot)                                                   \
    do {                                                                                           \
        if ((slot) >= 0 && (slot) <= OBJECT_TEXTURE_COUNT - 1) {                                   \
            if (HasTextureHandle(&g_objectTextures[(slot)])) {                                     \
                (texture) = &g_objectTextures[(slot)];                                             \
            } else {                                                                               \
                (texture) = &g_npcTexture;                                                         \
            }                                                                                      \
        } else {                                                                                   \
            (texture) = &g_npcTexture;                                                             \
        }                                                                                          \
    } while (0)

#endif
