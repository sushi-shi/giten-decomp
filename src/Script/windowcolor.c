#include <rva.h>

#include <Script/ScriptOps.h>
#include <Script/TextState.h>
#include <Script/WindowReverseMode.h>
#include <Text/TextPlane.h>
#include <Text/TextPlaneAttr.h>
#include <Text/TextWindow.h>

void SetWindowReverse(i16 window, i16 mode) {
    switch (mode) {
        case WINDOW_ATTR_RESET_AND_REVERSE:
            ResetTextPlaneAttr(window);
        case WINDOW_ATTR_REVERSE:
            ReverseTextPlaneAttr(window);
            break;
        case WINDOW_ATTR_RESET:
            ResetTextPlaneAttr(window);
            break;
    }
}

void OpSetWindowColor(i16 window, i16 part) {
    SetTextPlaneColor(window, part, ReadScriptValue());
}

void StashWindowColor(i16 window, i32 save) {
    if (save == 1) {
        SaveTextPlaneAttr(window);
    } else {
        RestoreTextPlaneAttr(window);
    }
}

void SwitchWindowAttr(i16 window, u16 attr) {
    if (IsTextPlaneAttrSaved(window)) {
        RestoreTextPlaneAttr(window);
        RestoreTextPlaneIndentMode(window);
    }
    SaveTextPlaneAttr(window);
    SetTextPlaneAttr(window, attr);
    SaveTextPlaneIndentMode(window);
    SetTextPlaneIndentEnabled(window, 0);
    SetTextPlaneCursor(window, 0, GetTextPlaneCursorY(window));
}

void RestoreWindowAttr(i16 window) {
    RestoreTextPlaneAttr(window);
    RestoreTextPlaneIndentMode(window);
    ApplyTextPlaneIndent(window);
}

void BeginWindowAltText(i16 window) {
    SwitchWindowAttr(window, GetTextPlaneNormalAttr(window));
    SetTextWindowScrollTop(window, 0);
}

void EndWindowAltText(i16 window) {
    RestoreWindowAttr(window);
    SetTextWindowScrollTop(window, 2);
}

void BeginWindowInstantText(i16 window) {
    SwitchWindowAttr(window, GetTextPlaneAccentAttr(window));
    SetTextWindowScrollTop(window, 2);
    ClearTextPlane(window);
    RepaintTextPlane(window, 3);
    ClearTextPeriod();
    PushTextDelay(0);
}

void EndWindowInstantText(i16 window) {
    RestoreWindowAttr(window);
    PopTextDelay();
    AdvanceWindowLine(window);
}

void ResetWindowAltColor(i16 window) {
    ResetTextPlaneNormalAttr(window);
}

void OpSetWindowAltColor(i16 window) {
    SetTextPlaneNormalAttr(window, ReadScriptValue());
}

void ResetWindowInstantColor(i16 window) {
    ResetTextPlaneAccentAttr(window);
}

void OpSetWindowInstantColor(i16 window) {
    SetTextPlaneAccentAttr(window, ReadScriptValue());
}
