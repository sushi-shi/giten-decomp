#ifndef GITEN_TEXT_TEXTWINDOW_H
#define GITEN_TEXT_TEXTWINDOW_H

#include <rva.h>

#include <EnumDomain.h>
#include <Text/MenuLineFlags.h>
#include <Text/TextEvent.h>

void SetWindowOpaqueBg(i16 window, i32 on);

void SetWindowAttrFlag1(i16 window, i32 on);

void SetWindowHalfWidth(i16 window, i32 on);

void SetWindowAttrFlag2(i16 window, i32 on);

i16 CloseTextWindow(i16 window);

i16 SetTextWindowScrollTop(i16 window, i16 top);

u16 TakeWindowDeferredChar(i16 window);

i16 AdvanceWindowLine(i16 window);

i16 CreateTextPlane(u16 kind, i16 arg);

void SetTextPlaneCursor(i16 plane, i16 x, i16 y);

i16 SetTextPlaneFirstSelectableRow(i16 plane, i16 pos, i16 inLines);

i16 SetTextPlaneHighlightMode(i16 plane, i16 mode);

void ResetTextPlaneMenu(i16 plane, i16 line, i16 cancelEnabled);

void ClearTextPlaneHighlight(i16 plane);

struct MenuLine;
struct MenuLine* AddMenuLine(i16 plane, const char* text, i16 attr, i16 value, i16 flags);

void SetTextPlaneMenuOrigin(i16 plane, i16 x, i16 y);
i16 SetTextPlaneCancelEnabled(i16 plane, i16 on);
void DrawStatusImage(i16 x, i16 y, i16 index);
void DrawPlaneImage(i16 plane, i16 x, i16 y, i16 index);

i16 PollMenuInput(i16 plane);

void EraseTextPlaneText(i16 plane);

void ClearTextPlane(i16 plane);

#endif
