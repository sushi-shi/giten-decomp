#ifndef GITEN_TEXT_TEXTPLANE_H
#define GITEN_TEXT_TEXTPLANE_H

#include <rva.h>

#include <Win32.h>

#include <Enums.h>
#include <Ints.h>
#include <Text/MenuLineFlags.h>
#include <Text/TextAttr.h>
#include <Text/TextEvent.h>

#define TEXT_PLANE_COUNT 37

#define TEXT_PLANE_NONE (-1)

enum {
    TEXT_PLANE_RETAINED_SLOT = 0
};

void InitTextPlaneSlots(void);
i16 FreeTextPlane(u16 plane);

void SaveAndResetTextPlaneAttrs(i16 plane);
void ForgetTextPlaneAttr(i16 plane);

#define TEXT_PLANE_MAX_ROWS 20
#define TEXT_PLANE_MAX_COLS 80

#define TEXT_PLANE_KIND_ANALYZE_NAME 0x0f
#define TEXT_PLANE_KIND_TWO_COLUMN_MENU 0x13
#define TEXT_PLANE_KIND_KEYPAD 0x23

#define TEXT_PLANE_FREE 0xffff

#define TEXT_HIGHLIGHT_FOREGROUND_DIM 0
#define TEXT_HIGHLIGHT_FOREGROUND_BACKGROUND 1
#define TEXT_MENU_HIGHLIGHT_NONE (-1)

typedef struct TextPlaneFlags {
    i16 indentEnabled : 1;
    i16 savedIndentEnabled : 1;
    i16 attrSaved : 1;
    i16 cancelEnabled : 1;
    i16 twoColumns : 1;
    i16 highlight : 3;
    i16 flag8 : 1;
} TextPlaneFlags;

typedef struct MenuLine {
    struct MenuLine* next;
    struct MenuLine* prev;
    char* text;
    i16 attr;
    i16 value;
    i16 flags;
} MenuLine;

typedef struct TextPoint {
    i16 x;
    i16 y;
} TextPoint;

typedef struct TextPlane {
    u16 kind;
    i16 arg;
    i16 cols;
    i16 rows;
    i16 cursorX;
    i16 cursorY;
    i16 indent;
    i16 headerRows;
    i16 lineStep;
    TextAttr attr;
    TextAttr normalAttr;
    TextAttr accentAttr;
    TextAttr savedAttr;
    TextPlaneFlags flags;
    u16 deferredChar;
    u8** text;
    TextAttr** attrs;
    i16 firstSelectableRow;
    i16 menuX;
    i16 menuY;
    i16 highlightX;
    i16 highlightY;
    struct MenuLine* menuLines;
    b32 visible;
    i32 left;
    i32 top;
    RECT sourceRect;
    struct IDirectDrawSurface* surface;
    struct IDirectDrawSurface* glyphSurface;
} TextPlane;

#define TextPlaneTextRow(textPlane, rowIndex) ((textPlane)->text[(rowIndex)])

#define TextPlaneAttrRow(textPlane, rowIndex) ((textPlane)->attrs[(rowIndex)])

static __inline void StoreTextCell(u8* text, TextAttr* attrs, i16 column, u8 byte, u16 attr) {
    text[column] = byte;
    attrs[column].value = attr;
}

#define SaveCurrentTextAttr(textPlane)                                                             \
    do {                                                                                           \
        (textPlane)->savedAttr = (textPlane)->attr;                                                \
        (textPlane)->flags.attrSaved = 1;                                                          \
    } while (0)

extern TextPlane g_textPlanes[TEXT_PLANE_COUNT];

#define GetTextPlane(index) (&g_textPlanes[(index)])

typedef void (*TextPlaneHook)(i16 plane, i16 event, i16 value);

#define IsTwoByteTextChar(code) ((code) >= 0x100)

i16 ReadTextChar(u16* code, const u8* text, i16 pos);

i16 DrawTextCell(i16 plane, u16 code, u16 attr, i16 px, i16 y);
#define DrawNextTextCell(plane, textPlane, column, rowIndex, pixelX)                               \
    do {                                                                                           \
        u16 cellCode;                                                                              \
        u16 cellAttr = TextPlaneAttrRow(textPlane, rowIndex)[(column)].value;                      \
        if (TextPlaneTextRow(textPlane, rowIndex)[(column)] == 0) {                                \
            (column)++;                                                                            \
        } else {                                                                                   \
            i16 nextColumn =                                                                       \
                ReadTextChar(&cellCode, TextPlaneTextRow(textPlane, rowIndex), (column));          \
            (pixelX) = DrawTextCell((plane), cellCode, cellAttr, (pixelX), (rowIndex));            \
            (column) = nextColumn;                                                                 \
        }                                                                                          \
    } while (0)

void RedrawTextPlane(i16 plane);
void RedrawTextRun(i16 plane, i16 x, i16 y, i16 count);
i16 ToggleTextRunHighlight(i16 plane, i16 x, i16 y);
i16 SetTextRunAttr(i16 plane, i16 x, i16 y, u16 attr);

void RefreshTextPlane(i16 plane);
void ToggleTextHighlight(i16 plane, i16 x, i16 y);
void PaintTextRun(i16 plane, i16 x, i16 y, u16 attr);
TextPlaneHook SetTextPlaneHook(TextPlaneHook hook);
void CallTextPlaneHook(i16 plane, i16 event, i16 value);

i16 ClearTextPlaneLine(i16 plane, i16 row);
void MoveTextPlaneCursorToPrevLine(i16 plane);
void HomeTextPlaneCursor(i16 plane);
void FreeMenuLines(i16 plane);
MenuLine* GetMenuLine(i16 plane, i16 index);
i16 GetMenuLineAt(i16 plane, i16 x, i16 y);
i16 SetMenuLineAttr(i16 plane, i16 index, i16 attr);
TextPoint GetMenuLinePos(i16 plane, i16 index);
TextPoint GetTextPlaneSize(i16 plane);

i16 ResetTextPlaneLineStep(i16 plane, i16 step);

void RepaintTextPlane(i16 plane, i16 mode);

MenuLine* FindMenuLineByValue(i16 plane, i16 value);

i16 PutTextChar(i16 plane, u16 ch, struct TextState* state, i16 choosing);

#endif
