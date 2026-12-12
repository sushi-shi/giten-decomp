#ifndef GITEN_PLATFORM_WINMAIN_H
#define GITEN_PLATFORM_WINMAIN_H

#include <rva.h>

#include <Win32.h>

extern HWND g_mainWindow;
extern RECT g_windowRect;

LRESULT CALLBACK MainWindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

void ResetDisplayGlobals(void);

void RenderSceneMode(BOOL draw);
void RenderPictureMode(BOOL draw);
void RenderBlankMode(BOOL draw);

b32 CreateMainWindow(HINSTANCE instance);

#endif
