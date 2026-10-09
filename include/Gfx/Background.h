#ifndef GITEN_GFX_BACKGROUND_H
#define GITEN_GFX_BACKGROUND_H

#include <rva.h>

#include <Ints.h>

struct ImageRequest;

// Reads one selected BMP (kind 0 and the request variant); nonpositive
// skips select the first bitmap. Caller resource-selection roles are unproved.
void* LoadImageBitmap(struct ImageRequest* request, i16 skip);

// Loads background picture `image` (record 0x5000 + image) and draws it.
// @identity-TODO: the role of `arg` (the request variant and the loader's
// second argument) is unrecovered.
void ShowBackground(i16 image, i16 arg);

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
