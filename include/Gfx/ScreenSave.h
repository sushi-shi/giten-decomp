#ifndef GITEN_GFX_SCREENSAVE_H
#define GITEN_GFX_SCREENSAVE_H

#include <rva.h>

#include <Gfx/VramAccess.h>
#include <Ints.h>

#define SCREEN_SAVE_STORAGE_DWORDS 4

extern i16 g_fieldRedrawRequest;

void RestoreSavedCursor(i16* offset);

void SetScreenSaveOffset(i16* offset, i16 column, i16 row);

void ApplyTextCursor();
b32 AllocScreenSave(i32* save);
b32 FreeScreenSave(i32* save);
b32 CaptureScreenSave(i32* save);
b32 RestoreScreenSave(i32* save);

static __inline void CaptureScreenSaveWithState(i32* save) {
    i16 state = SaveDrawState();
    CaptureScreenSave(save);
    RestoreDrawState(state);
}

static __inline void RestoreScreenSaveWithState(i32* save) {
    i16 state = SaveDrawState();
    RestoreScreenSave(save);
    RestoreDrawState(state);
}

void RequestRefresh(void);

b16 RedrawScreen(i16 drawView, i16 unused);

#endif
