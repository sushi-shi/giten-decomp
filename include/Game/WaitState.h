#ifndef GITEN_GAME_WAITSTATE_H
#define GITEN_GAME_WAITSTATE_H

#include <rva.h>

#include <EnumDomain.h>
#include <Platform/ScreenFade.h>

typedef enum WaitMode {
    WAIT_FRAMES = 0,
    WAIT_INPUT = 1,
    WAIT_INPUT_OR_FRAMES = 2,
    WAIT_FADE = 3,
} WaitMode;

typedef enum WaitInputMask {
    WAIT_ON_LEFT_DOWN = 1,
    WAIT_ON_LEFT_PRESSED = 2,
    WAIT_ON_ANY_INPUT = 0xffff
} WaitInputMask;

void PushWaitState(i16 mode, u16 inputMask, u16 frames, i16 unused);

static __inline void StartScreenFadeAndPushWait(i16 mode, i16 framesPerAlphaStep) {
    StartScreenFade(mode, framesPerAlphaStep);
    PushWaitState(WAIT_FADE, 0, 0, -1);
}

void QueueScreenFadeAndWait(i16 mode, i16 framesPerAlphaStep);

void PushWaitAndStartScreenFade(i16 mode, i16 framesPerAlphaStep);

i16 PushMessageBox(i16 window, const char* text);

#endif
