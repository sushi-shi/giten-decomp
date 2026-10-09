// @identity-TODO: the owning TU is unproven; this unit holds one contiguous
// retail span until link-order evidence names it.

#include <rva.h>

#include <File/DataFile.h>
#include <File/DataFileKind.h>
#include <File/DataTableId.h>
#include <Game/FieldSight.h>
#include <Gfx/Background.h>
#include <Gfx/Bitmap.h>
#include <Gfx/SpriteBitmap.h>
#include <Gfx/Vram.h>
#include <Gfx/VramCell.h>
#include <Mem/Alloc.h>
#include <Mem/Handle.h>
#include <Platform/PlatformApi.h>

#include <io.h>
#include <stdio.h>
#include <string.h>

// @identity-TODO: shared with the map-bit helpers further on; the first
// user in link order is here, which does not prove ownership.
DATA(0x00064280)
const u8 g_msbBitMasks[CHAR_BIT] = {0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01};

// Storage for the mask as loaded from its data file and for the working copy.
DATA(0x00071700)
static MaskGrid s_savedMaskData = {0};

DATA(0x00073b00)
static MaskGrid s_maskData = {0};

// The mask as loaded from its data file, and the working copy drawn against.
DATA(0x00075f00)
static MaskGrid* s_savedMask = NULL;

DATA(0x00075f04)
static MaskGrid* s_mask = NULL;

// @identity-TODO: the original name is unknown; the upload has no Windows reader.
DATA(0x00075f08)
static u8 s_paletteRgb[PALETTE_SIZE][3] = {0};

// The 16 stored palette colour words and how many users hold each one.
// Nothing in this image reads the colours back.
DATA(0x00075f38)
static i16 s_paletteColors[PALETTE_SIZE] = {0};

DATA(0x00075f58)
static i16 s_paletteRefs[PALETTE_SIZE] = {0};

// @identity-TODO: the original name is unknown; the upload has no Windows reader.
DATA(0x00075f78)
static u8* s_paletteRgbTarget = NULL;

// Bit 0x40: a palette entry or mode changed; bit 0x80: a change awaits
// upload. No reader of the queued bit survives in this image.
DATA(0x00075f7c)
static GZ_ENUM_STORAGE(PaletteUpdateFlags, u8) s_paletteFlags = 0;

// The party cell and the cell ahead select the wall material independently.
DATA(0x00075f80)
static GZ_ENUM_STORAGE(CellPaletteMode, i16) s_areaPaletteMode = CELL_PALETTE_NORMAL;

DATA(0x00075f84)
static GZ_ENUM_STORAGE(CellPaletteMode, i16) s_viewPaletteMode = CELL_PALETTE_NORMAL;

static __inline void StorePaletteColor(i16 index, i16 color) {
    s_paletteColors[index] = color;
}

RVA(0x00002b70, 0x71)
void ResetMask(b16 copySaved) {
    u16 size;
    s_mask->rect = s_savedMask->rect;
    size = s_mask->rect.height * s_mask->rect.width;
    if (copySaved) {
        memcpy(s_mask->bits, s_savedMask->bits, size);
    } else {
        memset(s_mask->bits, 0, size);
    }
}

// Loads the map mask from its data file into the saved buffer, then copies it.
RVA(0x00002bf0, 0x69)
void LoadMask(void) {
    u16 size;
    FILE* fp = OpenDataFile(DATA_TABLE_MAP_MASK, DATA_FILE_TABLE, 0);
    fread(&size, sizeof(size), 1, fp);
    s_savedMask = &s_savedMaskData;
    s_mask = &s_maskData;
    fread(s_savedMask, 1, size, fp);
    CloseDataFile(fp);
    ResetMask(true);
}

// @identity-TODO: called right before ResetMask(1) when a map or mode is
// entered; the Windows build keeps an empty body.
RVA(0x00002c60, 0x1)
void ClearMaskView(void) {}

// Clears the pixel pair where byte column `column` meets the next one.
// @dead-code
// Zero-ref: no rel32 caller, data slot or address-taking (giten sema xref --tree).
RVA(0x00002c70, 0x65)
void ClearMaskSeam(i16 column) {
    i16 i;
    i16 index;
    index = (column - s_mask->rect.left) * s_mask->rect.height;
    for (i = 0; i < s_mask->rect.height; i++) {
        s_mask->bits[index++] &= 0xfe;
    }
    for (i = 0; i < s_mask->rect.height; i++) {
        s_mask->bits[index++] &= 0x7f;
    }
}

RVA(0x00002ce0, 0x76)
void GetMaskColumn(u8* out, i16 column, i16 line) {
    i16 i;
    i16 start;
    if (!IsMaskColumnInBounds(s_mask, column)) {
        memset(out, 0, VRAM_CELL_ROWS);
        return;
    }
    start = GetMaskGridOffset(s_mask, column, line);
    for (i = start; i < start + VRAM_CELL_ROWS; i++) {
        if (line >= s_mask->rect.top && line <= s_mask->rect.bottom) {
            *out++ = s_mask->bits[i];
        } else {
            *out++ = 0;
        }
        line++;
    }
}

// @dead-code
// Zero-ref: no rel32 caller, data slot or address-taking (giten sema xref --tree).
RVA(0x00002d60, 0x47)
u8 GetMaskByte(i16 column, i16 line) {
    i16 index;
    if (!IsMaskColumnInBounds(s_mask, column) || s_mask->rect.top > line
        || s_mask->rect.bottom < line) {
        return 0;
    }
    index = GetMaskGridOffset(s_mask, column, line);
    return s_mask->bits[index];
}

RVA(0x00002db0, 0x18)
void ReadMaskColumn(u8* out, i16 column, i16 line) {
    GetMaskColumn(out, column, line);
}

// @dead-code
// Zero-ref: no rel32 caller, data slot or address-taking (giten sema xref --tree).
RVA(0x00002dd0, 0x7f)
void WriteMaskColumn(const u8* src, i16 column, i16 line, i16 set) {
    i16 start;
    i16 k;
    if (!IsMaskColumnInBounds(s_mask, column)) {
        return;
    }
    start = GetMaskGridOffset(s_mask, column, line);
    for (k = 0; k < VRAM_CELL_ROWS; line++, k++) {
        if (line >= s_mask->rect.top && line <= s_mask->rect.bottom) {
            if (set) {
                s_mask->bits[start + k] |= src[k];
            } else {
                s_mask->bits[start + k] &= ~src[k];
            }
        }
    }
}

// @dead-code
// Zero-ref: no rel32 caller, data slot or address-taking (giten sema xref --tree).
RVA(0x00002e50, 0x68)
i16 GetMaskPixelBit(i16 x, i16 line) {
    u16 pixel = x;
    i16 column = x / CHAR_BIT;
    if (!IsMaskColumnInBounds(s_mask, column) || s_mask->rect.top > line
        || s_mask->rect.bottom < line) {
        return 0;
    }
    return s_mask->bits[GetMaskGridOffset(s_mask, column, line)] & GetMsbBitMask(pixel);
}

// @early-stop: retail keeps an 8-step word-store loop through base+offset;
// with no asynchronous reader of the colours, cl merges the zero stores into
// four dword stores. Pointer, int-index and fused-loop forms merge them too;
// an int index passed through StorePaletteColor keeps a sign-extending loop.
// @dead-code
// Zero-ref: no rel32 caller, data slot or address-taking (giten sema xref --tree).
RVA(0x00002ec0, 0x2b)
void ResetUpperPalette(void) {
    i16 i;
    memset(&s_paletteRefs[PALETTE_UPPER_FIRST], 0, sizeof s_paletteRefs / 2);
    for (i = PALETTE_UPPER_FIRST; i < PALETTE_SIZE; i++) {
        StorePaletteColor(i, 0);
    }
}

RVA(0x00002ef0, 0x5)
PaletteState* SavePaletteState(PaletteState* state, i16 mode) {
    return state;
}

RVA(0x00002f00, 0x5)
PaletteState* RestorePaletteState(PaletteState* state, i16 release) {
    return state;
}

// @dead-code
// Zero-ref: no retail call, jump or relocated pointer reaches this helper.
// The legacy colour lookup is disabled; its fallback entry remains.
RVA(0x00002f10, 0x3)
u8 FindPaletteEntry(i16 color) {
    return 2;
}

RVA(0x00002f20, 0x1d)
void RetainPaletteEntry(u8 index) {
    i16* ref;
    if (index < PALETTE_SIZE) {
        ref = &s_paletteRefs[index];
        (*ref)++;
    }
}

RVA(0x00002f40, 0x28)
b16 SetPaletteColor(u8 index, i16 color) {
    if (index < PALETTE_SIZE) {
        StorePaletteColor(index, color);
        MarkPaletteDirty();
        return true;
    }
    return false;
}

// @identity-TODO: this palette hook has no recovered API name or signature;
// its empty body and placement between palette-entry operations are proven.
// @dead-code
// Zero-ref: no effective call/jump, relocated pointer or data slot reaches it.
RVA(0x00002f70, 0x1)
void UnusedPaletteUpdateHook(void) {}

RVA(0x00002f80, 0x23)
void SetAndRetainPaletteEntry(u8 index, i16 color) {
    if (SetPaletteColor(index, color)) {
        RetainPaletteEntry(index);
    }
}

// Convert packed 0xGRB to packed 0xRGB; each component stays four bits.
RVA(0x00002fb0, 0x21)
u32 Grb12ToRgb12(u32 grb) {
    u32 green =
        (grb >> PALETTE_COMPONENT_BITS) & (PALETTE_COMPONENT_MASK << PALETTE_COMPONENT_BITS);
    u32 red = ((u8)grb & (PALETTE_COMPONENT_MASK << PALETTE_COMPONENT_BITS))
              << PALETTE_COMPONENT_BITS;
    u32 blue = grb & PALETTE_COMPONENT_MASK;
    return red | green | blue;
}

RVA(0x00002fe0, 0x26)
void ReleasePaletteEntry(u8 index) {
    i16* ref;
    if (index < PALETTE_SIZE) {
        ref = &s_paletteRefs[index];
        if (*ref > 0) {
            (*ref)--;
        }
    }
}

// @early-stop: retail loads, ORs and stores the flag byte separately; cl
// folds the update into one `or byte ptr` unless the byte is volatile, and no
// asynchronous writer or reader exists. A bitfield form folds too.
RVA(0x00003010, 0xd)
void MarkPaletteDirty(void) {
    s_paletteFlags |= PALETTE_UPDATE_DIRTY;
}

RVA(0x00003020, 0x1d)
void SetAreaPaletteMode(GZ_ENUM_PARAM(CellPaletteMode, i16) mode) {
    i16 changed = s_areaPaletteMode - mode;
    s_areaPaletteMode = mode;
    if (changed) {
        MarkPaletteDirty();
    }
}

RVA(0x00003040, 0x7)
GZ_ENUM_RETURN(CellPaletteMode, i16) GetAreaPaletteMode(void) {
    return s_areaPaletteMode;
}

RVA(0x00003050, 0xc)
void SetViewPaletteMode(GZ_ENUM_PARAM(CellPaletteMode, i16) mode) {
    s_viewPaletteMode = mode;
}

RVA(0x00003060, 0x7)
GZ_ENUM_RETURN(CellPaletteMode, i16) GetViewPaletteMode(void) {
    return s_viewPaletteMode;
}

// Turns a pending change into a queued upload.
// @early-stop: retail re-reads the flag byte for each update; cl merges the
// test and both updates into one load and store unless the byte is volatile,
// and no asynchronous writer or reader exists. A bitfield form merges too.
// @dead-code
// Zero-ref: no rel32 caller, data slot or address-taking (giten sema xref --tree).
RVA(0x00003070, 0x25)
void QueuePaletteUpload(void) {
    if (s_paletteFlags & PALETTE_UPDATE_DIRTY) {
        s_paletteFlags |= PALETTE_UPDATE_QUEUED;
        s_paletteFlags &= ~PALETTE_UPDATE_DIRTY;
    }
}

// @identity-TODO: the following disabled palette hooks have no recovered
// signatures or API names; their observed bodies do nothing.
// @dead-code
// Zero-ref: no effective rel32 caller, relocated pointer or data slot.
RVA(0x000030a0, 0x1)
void SkipQueuedPaletteUpload(void) {}

// @identity-TODO: original API name and signature are unproven.
// @dead-code
// Zero-ref: no effective rel32 caller, relocated pointer or data slot.
RVA(0x000030b0, 0x1)
void SkipPaletteModeChange(void) {}

// @identity-TODO: original API name and signature are unproven.
// @dead-code
// Zero-ref: no effective rel32 caller, relocated pointer or data slot.
RVA(0x000030c0, 0x1)
void SkipPaletteSync(void) {}

// @dead-code
// Zero-ref: no retail call, jump or relocated pointer reaches this helper.
RVA(0x000030d0, 0x27)
void ReleaseImagePalette(ImagePalette* palette) {
    i16 i;
    for (i = 0; i < PALETTE_SIZE; i++) {
        if (palette->entries[i] != PALETTE_ENTRY_NONE) {
            ReleasePaletteEntry(palette->entries[i]);
            palette->entries[i] = PALETTE_ENTRY_NONE;
        }
    }
}

// @identity-TODO: this empty palette-cleanup hook's signature is unknown.
// @dead-code
// Zero-ref: no effective rel32 caller, relocated pointer or data slot.
RVA(0x00003100, 0x1)
void SkipImagePaletteCleanup(void) {}

// @identity-TODO: the unused zero-valued image result's role is unknown.
// @dead-code
// Zero-ref: no effective rel32 caller, relocated pointer or data slot.
RVA(0x00003110, 0x3)
b32 GetLegacyImagePaletteResult(void) {
    return false;
}

// @identity-TODO: the original image API ownership is unknown. Windows
// ignores the old slot value and returns zero; callers store it back.
RVA(0x00003120, 0x3)
u32 ResetCachedImageHandle(u32 handle) {
    return 0;
}

// Reload a caller-owned size after the allocation.
#define ReadImageBytes(block, file, byteCount)                                                     \
    do {                                                                                           \
        (block) = AllocClearedLong(1, (byteCount));                                                \
        fread((block), (byteCount), 1, (file));                                                    \
    } while (0)

RVA(0x00003130, 0x58)
void* LoadImageData(ImageRequest* request) {
    void* block = NULL;
    FILE* fp = OpenDataFile(request->file, DATA_FILE_IMAGE, request->variant);
    i32 size;
    if (fp != NULL) {
        size = _filelength(_fileno(fp));
        ReadImageBytes(block, fp, size);
    }
    CloseDataFile(fp);
    return block;
}

RVA(0x00003190, 0x5e)
void* LoadImageDataWithSize(ImageRequest* request, i32* size) {
    void* block = NULL;
    FILE* fp = OpenDataFile(request->file, DATA_FILE_IMAGE, request->variant);
    if (fp != NULL) {
        *size = _filelength(_fileno(fp));
        ReadImageBytes(block, fp, *size);
    }
    CloseDataFile(fp);
    return block;
}

// Read one selected BMP from the request file; nonpositive skips select
// the first bitmap. A failed seek returns without closing the original file.
RVA(0x000031f0, 0x79)
void* LoadImageBitmap(ImageRequest* request, i16 skip) {
    void* block = NULL;
    FILE* fp = OpenDataFile(request->file, DATA_FILE_IMAGE, request->variant);
    u32 size;
    i32 length;
    if (fp != NULL) {
        length = _filelength(_fileno(fp));
        fp = SeekBitmap(fp, skip, length, &size);
        if (fp == NULL) {
            return NULL;
        }
        ReadImageBytes(block, fp, size);
    }
    CloseDataFile(fp);
    return block;
}

RVA(0x00003270, 0x55)
void* LoadImageKind1(ImageRequest* request) {
    void* block = NULL;
    FILE* fp = OpenDataFile(request->file, DATA_FILE_IMAGE_FCH, 0);
    i32 size;
    if (fp != NULL) {
        size = _filelength(_fileno(fp));
        ReadImageBytes(block, fp, size);
    }
    CloseDataFile(fp);
    return block;
}

RVA(0x000032d0, 0x5f)
void* LoadImageFile(ImageRequest* request, i32* size) {
    void* block = NULL;
    FILE* fp = OpenDataFile(request->file, DATA_FILE_IMAGE_VARIANT, request->variant);
    if (fp != NULL) {
        *size = _filelength(_fileno(fp));
        ReadImageBytes(block, fp, *size);
    }
    CloseDataFile(fp);
    return block;
}

RVA(0x00003330, 0x10)
void* FreeImageFile(void* data) {
    return FreeBlock(data);
}

// @identity-TODO: three unused image-block results lack recovered signatures
// and original API names; only their zero-valued return bodies are proven.
// @dead-code
// Zero-ref: no effective rel32 caller, relocated pointer or data slot.
RVA(0x00003340, 0x3)
b32 GetLegacyImageHandleResult(void) {
    return false;
}

// @identity-TODO: original API name and signature are unproven.
// @dead-code
// Zero-ref: no effective rel32 caller, relocated pointer or data slot.
RVA(0x00003350, 0x3)
b32 GetLegacyImageBlockResult(void) {
    return false;
}

// @identity-TODO: original API name and signature are unproven.
// @dead-code
// Zero-ref: no effective rel32 caller, relocated pointer or data slot.
RVA(0x00003360, 0x3)
b32 GetLegacySpriteCopyResult(void) {
    return false;
}

// @dead-code
// Zero-ref: no rel32 caller, data slot or address-taking (giten sema xref).
RVA(0x00003370, 0x52)
i32 ReadImageBlockHandle(FILE* file) {
    u16 size;
    i32 handle;
    void* data;
    fread(&size, sizeof(size), 1, file);
    handle = AllocHandle(size);
    data = HandleWritePtr(handle);
    fread(data, 1, size, file);
    return handle;
}

// @dead-code
// Zero-ref: no rel32 caller, data slot or address-taking (giten sema xref).
RVA(0x000033d0, 0x12)
i32 ReleaseImageBlockHandle(i32 handle) {
    FreeHandle(handle);
    return handle;
}

RVA(0x000033f0, 0x41)
i32 CopySpriteBitmap(SpriteBitmap* image) {
    i32 size = image->height * image->width * SPRITE_DATA_UNIT_BYTES + sizeof(SpriteBitmap);
    i32 handle = AllocHandle(size);
    void* copy = HandleWritePtr(handle);
    u16 copySize = size;
    memmove(copy, image, copySize);
    return handle;
}
