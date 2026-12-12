#ifndef GITEN_GFX_EFFECTDRAW_H
#define GITEN_GFX_EFFECTDRAW_H

#include <rva.h>

#include <Gfx/EffectImageCode.h>
#include <Ints.h>

struct BmpFile;

#ifdef __cplusplus
extern "C" {
#endif

    void ClearEffectLayer(i16 unused);

    void DrawProjectedEffectSprite(EffectImageCode code, i16 x, i16 y);

    void DrawScreenEffectSprite(struct BmpFile* imageData, EffectImageCode code, i16 x, i16 y);

#ifdef __cplusplus
}
#endif

#endif
