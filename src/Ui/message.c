#include <rva.h>

#include <Game/FieldScreen.h>
#include <Game/ModeFlags.h>
#include <Game/StateStack.h>
#include <Script/Script.h>
#include <Script/ScriptVars.h>
#include <Text/Font.h>
#include <Text/TextPlane.h>
#include <Text/TextWindow.h>
#include <Text/WindowText.h>
#include <Ui/Message.h>
#include <Ui/MessageScript.h>

static i16 s_legacyMessageCount = 0;

static i16 s_legacyMessageValue = 60;

static i16 s_messageWindow = TEXT_PLANE_NONE;

static b16 s_textStateRefreshPending = false;

static i16 s_messageLifetime = 0;

static i16 s_messageHold = 0;

void PushTextWindowState(const char* text) {
    i16 plane;
    PushGameState(GAME_STATE_TEXT_WINDOW);
    plane = CreateTextPlane(15, 0x4000);
    PrintWindowText(plane, text, 0, 0, true);
    SetGamePhase(plane);
    s_textStateRefreshPending = false;
}

typedef enum TextWindowStateStep {
    TEXT_WINDOW_STEP_REPAINT = 0,
    TEXT_WINDOW_STEP_CLOSE = 1
} TextWindowStateStep;

b16 RunTextWindowState(void) {
    i16 plane;
    switch (GetGameSub()) {
        case TEXT_WINDOW_STEP_REPAINT:
            plane = GetGamePhase();
            RepaintTextPlane(plane, 1);
            NextGameSub();
            TestFeatureMask(1);
            break;
        case TEXT_WINDOW_STEP_CLOSE:
            CloseTextWindow(GetGamePhase());
            ReturnFromGameState();
            break;
    }
    if (s_textStateRefreshPending) {
        s_textStateRefreshPending = false;
        return UpdateFieldScreen(true);
    }
    return false;
}

i16 OpenMessageWindow(void) {
    if (s_messageWindow == TEXT_PLANE_NONE) {
        s_messageWindow = CreateTextPlane(15, 0);
    } else {
        ClearTextPlane(s_messageWindow);
    }
    ClearTextPlane(s_messageWindow);
    return s_messageWindow;
}

i16 OpenMessageText(void) {
    if (s_messageWindow == TEXT_PLANE_NONE) {
        s_messageWindow = CreateTextPlane(15, 0);
    }
    ClearTextPlaneText(s_messageWindow);
    return s_messageWindow;
}

void SetMessageLifetime(i16 ticks) {
    if (ticks < 1) {
        ticks = 15;
    }
    s_messageLifetime = ticks;
}

i16 SetMessageHold(i16 hold) {
    i16 old;
    if (hold == MESSAGE_HOLD_QUERY) {
        return s_messageHold;
    }
    if (s_messageWindow == TEXT_PLANE_NONE) {
        s_messageHold = true;
        return true;
    }
    old = s_messageHold;
    s_messageHold = hold;
    return old;
}

i16 RefreshMessageWindow(void) {
    if (s_messageWindow == TEXT_PLANE_NONE) {
        return s_messageWindow;
    }
    RepaintTextPlane(s_messageWindow, -2);
    s_messageHold = true;
    return s_messageWindow;
}

i16 StartMessageTimer(i16 ticks, b16 hold) {
    RefreshMessageWindow();
    SetMessageLifetime(ticks);
    SetMessageHold(hold);
    return ticks;
}

void ShowMessage(const char* text, i16 ticks) {
    OpenMessageWindow();
    PrintWindowText(s_messageWindow, text, 0, 1, true);
    StartMessageTimer(ticks, false);
}

i16 CloseMessageWindow(void) {
    if (s_messageWindow != TEXT_PLANE_NONE) {
        CloseTextWindow(s_messageWindow);
        s_messageWindow = TEXT_PLANE_NONE;
    }
    return s_messageWindow;
}

void TickMessageWindow(void) {
    if (s_messageWindow != TEXT_PLANE_NONE && s_messageHold == false && s_messageLifetime != 0) {
        if (--s_messageLifetime <= 0) {
            CloseMessageWindow();
        }
    }
}

void RunMessageScene(i16 scene, i16 entry, i16 ticks) {
    PushGameState(GAME_STATE_MESSAGE_SCENE_END);
    SetGamePhase(ticks);
    OpenMessageWindow();
    RefreshMessageWindow();
    SetMessageHold(true);
    StartDebugScene(scene, entry, s_messageWindow);
}

b16 FinishMessageScene(void) {
    SetMessageHold(false);
    SetMessageLifetime(GetGamePhase());
    ReturnFromGameState();
    return false;
}

void RunMessageScript(i16 script, i16 entry, i16 ticks) {
    b16 hold;
    OpenMessageWindow();
    hold = SetHold(true);
    RunScript(script, entry, s_messageWindow);
    SetHold(hold);
    StartMessageTimer(ticks, false);
}

void RunMessageTextScript(i16 script, i16 entry, i16 ticks) {
    b16 hold;
    OpenMessageText();
    hold = SetHold(true);
    RunScript(script, entry, s_messageWindow);
    SetHold(hold);
    StartMessageTimer(ticks, false);
}
