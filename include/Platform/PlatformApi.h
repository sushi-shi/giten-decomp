#ifndef GITEN_PLATFORM_PLATFORMAPI_H
#define GITEN_PLATFORM_PLATFORMAPI_H

#include <Gfx/Render.h>
#include <Ints.h>
#include <Platform/ScreenFade.h>

void GetSavePath(char* path, i16 slot);

void StopMusic(i16 unused);

void ResetRenderMode(void);
void EndSaveRenderMode(void);
void SetPictureRenderMode(void);
void SetLayersRenderMode(void);
void SetBlankStep(i16 step);

void WaitFrames(i16 count);
void RunFrame(void);
void ShowBusyCursor(void);
void HideBusyCursor(void);

i16 HasPendingNonNavigationRightClick(void);
void ClearPendingNonNavigationRightClick(void);

i32 GetWallCode(i32 x, i32 y, i32 side, i32 width, i32 height);

b32 RunMoveCommand(i16 command, i16 nextPhase);

void HideTextPlane(i16 plane);

#endif
