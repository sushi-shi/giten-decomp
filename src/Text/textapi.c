#include <rva.h>

#include <Text/TextPlane.h>

static TextPlaneHook s_hook;

void RefreshTextPlane(i16 plane) {
    RedrawTextPlane(plane);
}

void ToggleTextHighlight(i16 plane, i16 x, i16 y) {
    RedrawTextRun(plane, x, y, ToggleTextRunHighlight(plane, x, y));
}

void PaintTextRun(i16 plane, i16 x, i16 y, u16 attr) {
    RedrawTextRun(plane, x, y, SetTextRunAttr(plane, x, y, attr));
}

TextPlaneHook SetTextPlaneHook(TextPlaneHook hook) {
    TextPlaneHook old = s_hook;
    s_hook = hook;
    return old;
}

void CallTextPlaneHook(i16 plane, i16 event, i16 value) {
    if (s_hook != NULL) {
        s_hook(plane, event, value);
    }
}
