#include <rva.h>

#include <Game/StateStack.h>
#include <Game/WaitLoop.h>
#include <Game/WaitState.h>
#include <Input/Mouse.h>
#include <Platform/PlatformApi.h>
#include <Text/TextPlane.h>
#include <Text/TextWindow.h>
#include <Text/WindowText.h>

b16 StepWaitState(void) {
    u16 inputMask;
    switch (GetGamePhase()) {
        case WAIT_FRAMES:
            if (PrevGameSub() == 1) {
                ReturnFromGameState();
            }
            break;
        case WAIT_INPUT_OR_FRAMES:
            if (PrevGameSub() == 1) {
                HideBusyCursor();
                ReturnFromGameState();
                break;
            }
        case WAIT_INPUT:
            ShowBusyCursor();
            inputMask = GetGameStep();
            if ((inputMask & WAIT_ON_LEFT_DOWN) && (g_mousePosition.buttons & MOUSE_LEFT_DOWN)) {
                HideBusyCursor();
                ReturnFromGameState();
                break;
            }
            if ((inputMask & WAIT_ON_LEFT_PRESSED)
                && (g_mousePosition.buttons & MOUSE_LEFT_PRESSED)) {
                HideBusyCursor();
                ReturnFromGameState();
                break;
            }
            if (g_mousePosition.buttons & MOUSE_RIGHT_DOWN) {
                HideBusyCursor();
                ReturnFromGameState();
            }
            break;
        case WAIT_FADE:
            if (GetScreenFade() <= SCREEN_FADE_NONE) {
                ReturnFromGameState();
            }
            break;
    }
    return false;
}

void PushWaitState(i16 mode, u16 inputMask, u16 frames, i16 unused) {
    PushGameState(GAME_STATE_WAIT);
    SetGamePhase(mode);
    SetGameStep(inputMask);
    SetGameSub(frames);
}

b16 RunScreenFadeState(void) {
    i16 mode = GetGamePhase();
    i16 framesPerAlphaStep = GetGameStep();
    ReturnFromGameState();
    StartScreenFade(mode, framesPerAlphaStep);
    return false;
}

void QueueScreenFadeAndWait(i16 mode, i16 framesPerAlphaStep) {
    PushWaitState(WAIT_FADE, 0, 0, -1);
    PushGameState(GAME_STATE_SCREEN_FADE);
    SetGamePhase(mode);
    SetGameStep(framesPerAlphaStep);
}

void PushWaitAndStartScreenFade(i16 mode, i16 framesPerAlphaStep) {
    PushWaitState(WAIT_FADE, 0, 0, -1);
    StartScreenFade(mode, framesPerAlphaStep);
}

i16 PushMessageBox(i16 window, const char* text) {
    i16 plane;
    PushGameState(GAME_STATE_MESSAGE_BOX);
    plane = CreateTextPlane(window, 0x4000);
    PrintWindowText(plane, text, 0, 0, true);
    SetGamePhase(plane);
    return plane;
}

typedef enum MessageBoxStep {
    MESSAGE_BOX_STEP_WAIT = 0,
    MESSAGE_BOX_STEP_CLOSE = 1
} MessageBoxStep;

b16 RunMessageBoxState(void) {
    i16 plane = GetGamePhase();
    switch (GetGameStep()) {
        case MESSAGE_BOX_STEP_CLOSE:
            CloseTextWindow(plane);
            ReturnFromGameState();
            break;
        case MESSAGE_BOX_STEP_WAIT:
            NextGameStep();
            RepaintTextPlane(plane, 1);
            PushWaitState(WAIT_INPUT, 10, 0xffff, plane);
            break;
    }
    return false;
}
