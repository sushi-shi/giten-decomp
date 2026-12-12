#ifndef GITEN_UI_PANEL_H
#define GITEN_UI_PANEL_H

#include <rva.h>

#include <EnumDomain.h>
#include <Ints.h>
#include <Text/TextPlane.h>
#include <Util/BitChangeMode.h>

typedef enum PanelFlags {
    PANEL_FLAGS_NONE = 0,
    PANEL_ROW_CHECKED = 0x0001,
    PANEL_ALLOW_RIGHT_CLICK = 0x0002,
    PANEL_IGNORE_RIGHT_CLICK = 0x0004,
    PANEL_ROW_SAVED_CHECK = 0x0010,
    PANEL_ROW_SAVED_INPUT_DISABLED = 0x0080,
    PANEL_SKIP_HIT_TEST = 0x0800,
    PANEL_HIDDEN = 0x1000,
    PANEL_HANDLER_LOCKED = 0x2000,
    PANEL_HELD_BUTTON_INPUT = 0x4000,
    PANEL_INPUT_DISABLED = 0x8000
} PanelFlags;

struct PanelRow;
typedef i16 (*PanelRowHandler)(struct PanelRow* row, i16 value, i16 op);

typedef struct PanelRow {
    u16 flags;
    i16 id;
    i16 word04;
    PanelRowHandler handler;
} PanelRow;

typedef struct Panel {
    union {
        u16 flags;
        struct {
            u16 rightClick : 1;
            u16 : 15;
        } input;
    };
    i16 x;
    i16 y;
    i16 count;
    u32 image;
    i16 left;
    i16 top;
    u8 pad10[4];
    PanelRow rows[1];
} Panel;

static __inline i16 GetPanelTextCell(const Panel* panel) {
    return (panel->top + panel->y) * TEXT_PLANE_MAX_COLS + panel->left + panel->x;
}

static __inline i16 GetPanelRowCount(const Panel* panel) {
    return panel->count;
}

static __inline PanelRow* GetPanelRow(Panel* panel, i16 index) {
    return &panel->rows[index];
}

static __inline i32 IsPanelRowHidden(Panel* panel, i16 index) {
    return GetPanelRow(panel, index)->flags & PANEL_HIDDEN;
}

void SetPanelImage(i16 image);
Panel* CreateImagePanel(Panel* panel, i16 image, i16 count, i16 unused);
Panel* CreateKindPanel(Panel* panel, i16 image, i16 count, i16 kind);
Panel* CreateSequentialPanel(Panel* panel, i16 image, i16 count);
#define PANEL_POSITION_DEFAULT (-1)
Panel* CreatePositionedPanel(Panel* panel, i16 x, i16 y, i16 count, i16 kind);
Panel* ReleasePanel(Panel* panel, b16 freePanel);
i16 PanelRowHandlerDefault(PanelRow* row, i16 value, i16 op);
void SetPanelRowState(Panel* panel, i16 index, u16 flags);
void PaintPanel(Panel* panel, i16 mode);
enum {
    PANEL_INPUT_NONE = -1,
    PANEL_INPUT_CANCELLED = -2
};

i16 RunPanelInput(Panel* panel);

#define SetPanelPosition(panel, xValue, yValue) ((panel)->x = (xValue), (panel)->y = (yValue))

static __inline i16 WasPanelRightClicked(const Panel* panel) {
    return panel->input.rightClick;
}

static __inline void AssignPanelRowState(Panel* panel, i16 index, u16 flags) {
    GetPanelRow(panel, index)->flags = flags;
}

static __inline void InitPanelRow(Panel* panel, i16 index, i16 id, PanelRowHandler handler) {
    GetPanelRow(panel, index)->id = id;
    GetPanelRow(panel, index)->word04 = 0;
    GetPanelRow(panel, index)->handler = handler;
    AssignPanelRowState(panel, index, PANEL_FLAGS_NONE);
}

void SetFlagBits(u16* flags, u16 mask);
void ClearFlagBits(u16* flags, u16 mask);

static __inline void ClearPanelRowCheck(PanelRow* row) {
    ClearFlagBits(&row->flags, PANEL_ROW_CHECKED);
}

i16 ToggleFlagBits(u16* flags, u16 mask);
b32 TestFlagBits(u16* flags, u16 mask);
b32 TestPanelRowFlags(Panel* panel, i16 row, u16 mask);
void SetPanelRowFlags(Panel* panel, i16 row, u16 mask, i16 on);
b32 IsPanelRowChecked(Panel* panel, i16 row);
void ClearPanelChecks(Panel* panel);
void ClearPanelChecksAgain(Panel* panel);
void SavePanelChecks(Panel* panel);
void RestorePanelChecks(Panel* panel);
void SetPanelFlags(Panel* panel, u16 mask);
void ClearPanelFlags(Panel* panel, u16 mask);

i16 ApplyRowCheck(PanelRow* row, i16 value, i16 op);

#define HOTSPOT_AREA_NONE (-1)
void HighlightHotspot(i16 mode, i16 id, i16 on);

i16 HitTestHotspot(i16 id, i16 x, i16 y, i16 strict);

i16 GetPanelRowId(PanelRow* row);
void DrawPanel(Panel* panel, i16* cell, i16 mode);
void DrawPanelRow(Panel* panel, i16 x, i16 y, i16 row, i16 mode);
void ClearPanel(Panel* panel, i16* cell);
void ClearPanelRow(Panel* panel, i16 x, i16 y, i16 row);
i16 HitTestPanelRow(Panel* panel, i16 id, i16 x, i16 y, u16 flags);

void SetPanelSilent(i16 silent);
b16 IsPanelActive(i16 value);
Panel* ExchangeActivePanel(Panel* panel);
b16 CheckPanelLeftClick(Panel* panel);
b16 CheckPanelRightClick(Panel* panel);
i16 FindPanelRowAt(Panel* panel, i16 x, i16 y);
i16 RunPanelRow(Panel* panel, i16 row, i16 op);
i16 ClickPanel(Panel* panel);
i16 PollPanel(Panel* panel);

extern i16 g_panelClickX;
extern i16 g_panelClickY;

#endif
