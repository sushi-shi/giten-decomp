#ifndef GITEN_TEXT_TEXTATTR_H
#define GITEN_TEXT_TEXTATTR_H

#include <Enums.h>
#include <Ints.h>

typedef union TextAttr {
    u16 value;
    struct {
        u16 bg : 4;
        u16 dim : 4;
        u16 fg : 4;
        u16 flags : 4;
    };
} TextAttr;

#define SetTextAttrFlag(attr, mask, on)                                                            \
    do {                                                                                           \
        if (on) {                                                                                  \
            (attr)->flags |= (mask);                                                               \
        } else {                                                                                   \
            (attr)->flags &= ~(mask);                                                              \
        }                                                                                          \
    } while (0)

typedef enum TextColorIndex {
    TEXT_COLOR_BLACK = 0,
    TEXT_COLOR_DARK_RED = 1,
    TEXT_COLOR_DARK_GREEN = 2,
    TEXT_COLOR_OLIVE = 3,
    TEXT_COLOR_WHITE = 4,
    TEXT_COLOR_RED = 5,
    TEXT_COLOR_GREEN = 6,
    TEXT_COLOR_YELLOW = 7,
    TEXT_COLOR_NAVY = 8,
    TEXT_COLOR_PURPLE = 9,
    TEXT_COLOR_TEAL = 10,
    TEXT_COLOR_GREY = 11,
    TEXT_COLOR_DARK_GREY = 12,
    TEXT_COLOR_BLUE = 13,
    TEXT_COLOR_MAGENTA = 14,
    TEXT_COLOR_CYAN = 15
} TextColorIndex;

#define TEXT_ATTR(fg, dim, bg) (((fg) << 8) | ((dim) << 4) | (bg))

#define TEXT_ATTR_BG 0x000f
#define TEXT_ATTR_DIM 0x00f0
#define TEXT_ATTR_FG 0x0f00
#define TEXT_ATTR_OPAQUE 0x1000
#define TEXT_ATTR_FLAG1 0x2000
#define TEXT_ATTR_FLAG2 0x4000

#define TEXT_ATTR_DEFAULT TEXT_ATTR(TEXT_COLOR_WHITE, TEXT_COLOR_BLACK, TEXT_COLOR_BLACK)
#define TEXT_ATTR_NORMAL TEXT_ATTR(TEXT_COLOR_YELLOW, TEXT_COLOR_BLACK, TEXT_COLOR_BLACK)
#define TEXT_ATTR_ACCENT                                                                           \
    (TEXT_ATTR_FLAG1 | TEXT_ATTR(TEXT_COLOR_RED, TEXT_COLOR_WHITE, TEXT_COLOR_BLACK))

#define TEXT_ATTR_HALF_WIDTH 0x8000

#define GetTextGlyphWidth(attr) (((attr) & TEXT_ATTR_HALF_WIDTH) ? 8 : 16)

void SetTextAttrColorsToBackground(TextAttr* attr);
u16 SwapTextForegroundBackground(u16 value);
u16 SwapTextForegroundDim(u16 value);
u16 SwapTextDimBackground(u16 value);

#endif
