#ifndef GITEN_GFX_BACKGROUND_H
#define GITEN_GFX_BACKGROUND_H

#include <rva.h>

#include <Ints.h>

struct ImageRequest;

// Reads one selected BMP (kind 0 and the request variant); nonpositive
// skips select the first bitmap. Caller resource-selection roles are unproved.
void* LoadImageBitmap(struct ImageRequest* request, i16 skip);

// Loads a relative scene-picture ID into the scene surface.
// @identity-TODO: the same word selects the request variant and BMP skip;
// no independent record witness establishes the intended selection policy.
void ShowBackground(i16 image, i16 variant);

// Redraws the background of the party's map position.
void RestoreBackground(void);

// @identity-TODO: the third byte of a background's scene-cell parameters
// is passed to this empty Windows hook; its original role is unrecovered.
void BackgroundParameterNop(i16 parameter, i16 mode);
void RestoreBackgroundParameter(void);

// Legacy palette refresh request and completion wait; disabled on Windows.
RVA_DECL(0x000049b0)
void RequestPaletteRefresh(void);

RVA_DECL(0x000049c0)
void WaitPaletteRefresh(void);

static __inline void RefreshPalette(void) {
    RequestPaletteRefresh();
    WaitPaletteRefresh();
}

#endif // GITEN_GFX_BACKGROUND_H
