#ifndef GITEN_PLATFORM_WINMAININTERNAL_H
#define GITEN_PLATFORM_WINMAININTERNAL_H

#include <Ints.h>
#include <Platform/Direct3D.h>

static b32 NoMoveCommand(i16 nextPhase);
static b32 SlideForwardStep(D3DVALUE* progress);
static b32 SlideBackStep(D3DVALUE* progress);
static b32 SlideLeftStep(D3DVALUE* progress);
static b32 SlideRightStep(D3DVALUE* progress);
static b32 TurnLeftStep(D3DVALUE* progress);
static b32 TurnRightStep(D3DVALUE* progress);
static b32 TurnAroundStep(D3DVALUE* progress);
static b32 NoMoveStep(D3DVALUE* progress);

#endif // GITEN_PLATFORM_WINMAININTERNAL_H
