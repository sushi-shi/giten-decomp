#ifndef GITEN_GFX_VRAMACCESS_H
#define GITEN_GFX_VRAMACCESS_H

#include <Ints.h>

#define SCREEN_SAVE_DATA_UNIT_BYTES 4
#define SCREEN_SAVE_HANDLE_EXTRA_BYTES 128
#define SCREEN_SAVE_OFFSET_ROW_STRIDE 80
#define SCREEN_SAVE_REGION_ROW_STRIDE 640
#define CHECKER_PATTERN_DWORDS 8
#define CHECKER_PATTERN_BITS 0x55aa55aa
#define CHECKER_PATTERN_INVERSE_BITS 0xaa55aa55

// @identity-TODO: allocation proves a six-byte header followed by four
// bytes per dimension-product unit; Windows has no payload reader. The
// original payload encoding and offset coordinate units remain unproved.
typedef struct ScreenSaveHeader {
    i16 offset;
    i16 columns;
    i16 scanlines;
} ScreenSaveHeader;

static __inline void SetScreenSaveSize(ScreenSaveHeader* save, i16 columns, i16 scanlines) {
    save->columns = columns;
    save->scanlines = scanlines;
}

i32 AllocScreenSaveHandle(i16 columns, i16 scanlines);
ScreenSaveHeader* AllocScreenSaveBuffer(i16 columns, i16 scanlines);

// @identity-TODO: region rows expand by eight in the allocation helper;
// the original coordinate/payload interpretation has no Windows consumer.
typedef struct ScreenSaveRegion {
    i16 column;
    i16 row;
    i16 columns;
    i16 rows;
} ScreenSaveRegion;

ScreenSaveHeader* AllocRegionScreenSave(ScreenSaveRegion* region);

// @identity-TODO: bracket pairs around screen drawing. The begin side returns
// a token the caller hands back to the end side in ECX; the Windows build
// keeps them as empty bodies, so what state they saved is not recovered.
i16 SaveDrawState(void);
void __fastcall RestoreDrawState(i16 token);
i16 SaveScreenState(void);
i16 SaveCellState(void);
void __fastcall RestoreScreenState(i16 token);

void InitCheckerPatterns(void);

#endif // GITEN_GFX_VRAMACCESS_H
