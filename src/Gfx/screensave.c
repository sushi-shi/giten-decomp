#include <rva.h>

#include <Game/Automap.h>
#include <Game/FieldScreen.h>
#include <Game/InfoBar.h>
#include <Game/ModeFlags.h>
#include <Gfx/ScreenSave.h>
#include <Gfx/VramAccess.h>

#include <stddef.h>

static b16 s_refreshRequested;

i16 g_fieldRedrawRequest;

void SetScreenSaveOffset(i16* offset, i16 column, i16 row) {
    if (offset != NULL) {
        *offset = row * SCREEN_SAVE_OFFSET_ROW_STRIDE + column;
    }
}

void RestoreSavedCursor(i16* offset) {
    if (offset != NULL) {
        i16 token = SaveDrawState();
        RestoreDrawState(token);
    }
}

void ApplyTextCursor() {}

b32 AllocScreenSave(i32* save) {
    return false;
}

b32 FreeScreenSave(i32* save) {
    return false;
}

b32 CaptureScreenSave(i32* save) {
    return false;
}

b32 RestoreScreenSave(i32* save) {
    return false;
}

void RequestRefresh(void) {
    s_refreshRequested = true;
}

b16 RedrawScreen(i16 drawView, i16 unused) {
    FieldScreenNop(0);
    if (!TestModeFlags(MODE_WORLD_MAP)) {
        UpdateInfoBar();
    } else {
        RefreshInfoBar(1);
    }
    if (drawView) {
        DrawMapOverlay(g_party.field.pos);
    }
    g_fieldRedrawRequest = s_refreshRequested;
    s_refreshRequested = false;
    return true;
}
