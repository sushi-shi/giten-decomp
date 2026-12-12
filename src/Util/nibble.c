#include <rva.h>

#include <Text/TextAttr.h>

void SetTextAttrColorsToBackground(TextAttr* attr) {
    attr->fg = attr->bg;
    attr->dim = attr->bg;
}

u16 SwapTextForegroundBackground(u16 value) {
    TextAttr attr;
    TextAttr swapped;
    u16 fg;

    attr.value = value;
    swapped = attr;
    fg = attr.fg;
    swapped.fg = attr.bg;
    swapped.bg = fg;
    return swapped.value;
}

u16 SwapTextForegroundDim(u16 value) {
    TextAttr attr;
    TextAttr swapped;

    attr.value = value;
    swapped = attr;
    swapped.fg = attr.dim;
    swapped.dim = attr.fg;
    return swapped.value;
}

u16 SwapTextDimBackground(u16 value) {
    TextAttr attr;
    TextAttr swapped;

    attr.value = value;
    swapped = attr;
    swapped.dim = attr.bg;
    swapped.bg = attr.dim;
    return swapped.value;
}
