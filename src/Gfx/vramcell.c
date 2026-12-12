#include <rva.h>

#include <Gfx/VramCell.h>

u8* BuildCellMask(const u8 (*planes)[VRAM_CELL_PLANES], u8* mask) {
    i16 i;
    i16 j;
    for (i = 0; i < VRAM_CELL_ROWS; i++) {
        mask[i] = 0;
        for (j = 0; j < VRAM_CELL_PLANES; j++) {
            mask[i] |= planes[i][j];
        }
    }
    return mask;
}

void AndCellMask(CellRow* cell, const u8* mask) {
    i16 i;
    for (i = 0; i < VRAM_CELL_ROWS; i++) {
        cell[i].mask &= mask[i];
    }
}

void RemapCellPlanes(u8 (*planes)[VRAM_CELL_PLANES], const u8* entries) {}

void FillCell(CellRow* cell, i16 color) {}

void PackCell(CellRow* cell, const u8 (*planes)[VRAM_CELL_PLANES], const u8* mask) {
    i16 i;
    for (i = 0; i < VRAM_CELL_ROWS; i++) {
        PackCellRow(&cell[i], planes[i], mask[i], VRAM_CELL_PLANES);
    }
}

void PackCell3(CellRow3* cell, const u8 (*planes)[VRAM_CELL_PLANES], const u8* mask) {
    i16 i;
    for (i = 0; i < VRAM_CELL_ROWS; i++) {
        PackCellRow(&cell[i], planes[i], mask[i], 3);
    }
}

void PackCell2(CellRow2* cell, const u8 (*planes)[VRAM_CELL_PLANES], const u8* mask) {
    i16 i;
    for (i = 0; i < VRAM_CELL_ROWS; i++) {
        PackCellRow(&cell[i], planes[i], mask[i], 2);
    }
}

void PackCell1(CellRow1* cell, const u8 (*planes)[VRAM_CELL_PLANES], const u8* mask) {
    i16 i;
    for (i = 0; i < VRAM_CELL_ROWS; i++) {
        PackCellRow(&cell[i], planes[i], mask[i], 1);
    }
}

b32 GetLegacyCellPackResult(void) {
    return false;
}

b32 GetLegacyCellMaskResult(void) {
    return false;
}

b16 GetLegacyCellWidthResult(void) {
    return false;
}

b16 GetLegacyCellHeightResult(void) {
    return false;
}

ub8 GetLegacyCellPixelResult(void) {
    return false;
}

b16 GetLegacyCellPlaneResult(void) {
    return false;
}
