#ifndef GITEN_GFX_BACKGROUND_H
#define GITEN_GFX_BACKGROUND_H

#include <rva.h>

#include <Ints.h>

struct ImageRequest;

void* LoadImageBitmap(struct ImageRequest* request, i16 skip);

void ShowBackground(i16 image, i16 variant);

void RestoreBackground(void);

void BackgroundParameterNop(i16 parameter, i16 mode);
void RestoreBackgroundParameter(void);

void RequestPaletteRefresh(void);

void WaitPaletteRefresh(void);

static __inline void RefreshPalette(void) {
    RequestPaletteRefresh();
    WaitPaletteRefresh();
}

#endif
