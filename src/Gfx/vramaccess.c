#include <rva.h>

#include <Gfx/VramAccess.h>
#include <Gfx/VramCell.h>
#include <Mem/Alloc.h>
#include <Mem/Handle.h>

i16 SaveDrawState(void) {
    return 0;
}

void __fastcall RestoreDrawState(i16 token) {}

i32 AllocScreenSaveHandle(i16 columns, i16 scanlines) {
    i32 handle = AllocHandle(
        sizeof(ScreenSaveHeader) + columns * scanlines * SCREEN_SAVE_DATA_UNIT_BYTES
        + SCREEN_SAVE_HANDLE_EXTRA_BYTES
    );
    ScreenSaveHeader* save = HandleWritePtr(handle);
    SetScreenSaveSize(save, columns, scanlines);
    return handle;
}

ScreenSaveHeader* AllocScreenSaveBuffer(i16 columns, i16 scanlines) {
    ScreenSaveHeader* save = AllocCleared(
        1,
        sizeof(ScreenSaveHeader) + columns * scanlines * SCREEN_SAVE_DATA_UNIT_BYTES
    );
    SetScreenSaveSize(save, columns, scanlines);
    return save;
}

ScreenSaveHeader* AllocRegionScreenSave(ScreenSaveRegion* region) {
    ScreenSaveHeader* save = AllocScreenSaveBuffer(region->columns, region->rows * VRAM_CELL_ROWS);
    save->offset = region->row * SCREEN_SAVE_REGION_ROW_STRIDE;
    save->offset += region->column;
    return save;
}

u32 g_checkerPattern[CHECKER_PATTERN_DWORDS];

u32 g_checkerPatternInverse[CHECKER_PATTERN_DWORDS];

static i16 s_patternState;

void InitCheckerPatterns(void) {
    i16 i;
    for (i = 0; i < CHECKER_PATTERN_DWORDS; i++) {
        g_checkerPattern[i] = CHECKER_PATTERN_BITS;
    }
    for (i = 0; i < CHECKER_PATTERN_DWORDS; i++) {
        g_checkerPatternInverse[i] = CHECKER_PATTERN_INVERSE_BITS;
    }
    s_patternState = 0;
}

i16 SaveScreenState(void) {
    return 0;
}

b16 GetLegacyScreenStateToken(void) {
    return false;
}

i16 SaveCellState(void) {
    return 0;
}

void __fastcall RestoreScreenState(i16 token) {}

void SkipLegacyScreenRestore(void) {}

void SkipLegacyCellRestore(void) {}
