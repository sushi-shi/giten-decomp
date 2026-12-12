#include <rva.h>

#include <Script/ScriptOps.h>
#include <Script/TextState.h>
#include <Text/Font.h>

TextState g_textState;

i16 TickTextDelay(i16 skip) {
    if (g_textState.delayOn && g_textState.delayLeft != 0) {
        if (skip && !g_textState.delaySkipDisabled && !g_textState.flag7) {
            g_textState.delayLeft = 0;
            return 0;
        }
        g_textState.delayLeft -= 2;
        if (g_textState.delayLeft < 1) {
            g_textState.delayLeft = 0;
            return 0;
        }
        return g_textState.delayLeft;
    }
    return 0;
}

void AdvanceTextDelay(void) {
    if (g_textState.delayOn) {
        g_textState.delayLeft = g_textState.charDelay;
    }
    if (g_textState.delayRamp) {
        g_textState.charDelay += g_textState.delayStep;
    }
}

static __inline i16 ReadTextCharDelay(void) {
    i16 previous = g_textState.charDelay;
    g_textState.charDelay = ReadScriptValue();
    return previous;
}

i16 OpSetTextCharDelay(void) {
    return ReadTextCharDelay();
}

i16 EnableTextDelay(void) {
    i16 prev = g_textState.delayOn;
    g_textState.delayLeft = 0;
    g_textState.delayOn = true;
    return prev;
}

i16 DisableTextDelay(void) {
    i16 prev = g_textState.delayOn;
    g_textState.delayOn = false;
    g_textState.delayRamp = 0;
    return prev;
}

i16 OpReplaceTextCharDelay(void) {
    return ReadTextCharDelay();
}

static __inline b16 ExchangeTextDelaySkipDisabled(b16 disabled) {
    i16 previous = g_textState.delaySkipDisabled;
    g_textState.delaySkipDisabled = disabled;
    return previous;
}

i16 DisableTextDelaySkip(void) {
    return ExchangeTextDelaySkipDisabled(true);
}

i16 EnableTextDelaySkip(void) {
    return ExchangeTextDelaySkipDisabled(false);
}

void InitTextState(TextState* state) {
    if (!state->delayOn) {
        state->scrollEnabled = false;
        state->timedWait = false;
        state->inputWait = true;
    } else {
        state->inputWait = false;
        state->scrollEnabled = true;
        state->timedWait = true;
    }
    state->charDelay = 0;
    state->delayLeft = 0;
    state->delayStep = 0;
    state->waitFrames = 30;
    state->delayRamp = false;
    state->flag7 = false;
    state->messageHookEnabled = false;
    state->delaySkipDisabled = true;
}

void ResetTextStateInstant(void) {
    InitTextStateFlags(&g_textState, false, false);
    InitTextState(&g_textState);
}

void ResetTextStateDelayed(void) {
    InitTextStateFlags(&g_textState, true, true);
    InitTextState(&g_textState);
}

void OpSetTextWaitFrames(void) {
    g_textState.waitFrames = ReadScriptValue();
}

void SetTextTimedWait(i16 on) {
    g_textState.inputWait = on + 1;
    g_textState.timedWait = on;
}

void SetTextScrollMode(i16 on) {
    g_textState.scrollEnabled = on;
}

void PushTextDelay(i16 on) {
    g_textState.savedDelayOn = g_textState.delayOn;
    g_textState.delayOn = on;
}

void PopTextDelay(void) {
    g_textState.delayOn = g_textState.savedDelayOn;
}

void SetTextPeriod(i16 window) {
    g_textState.period = GetTextPlanePageLines(window);
}

void ReloadTextPeriod(void) {
    g_textState.periodLeft = g_textState.period;
}

void ClearTextPeriod(void) {
    g_textState.periodLeft = 0;
}

i16 IsTextMessageHookEnabled(void) {
    return g_textState.messageHookEnabled;
}

i16 TickTextPeriod(void) {
    if (--g_textState.periodLeft <= 0) {
        ReloadTextPeriod();
        return -1;
    }
    return 0;
}
