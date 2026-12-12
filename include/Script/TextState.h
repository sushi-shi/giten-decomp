#ifndef GITEN_SCRIPT_TEXTSTATE_H
#define GITEN_SCRIPT_TEXTSTATE_H

#include <rva.h>

#include <Ints.h>

typedef struct TextState {
    i16 flag0 : 1;
    i16 flag1 : 1;
    i16 delayOn : 1;
    i16 delayRamp : 1;
    i16 scrollEnabled : 1;
    i16 timedWait : 1;
    i16 inputWait : 1;
    i16 flag7 : 1;
    i16 delaySkipDisabled : 1;
    i16 savedDelayOn : 1;
    i16 messageHookEnabled : 1;
    i16 charDelay;
    i16 delayLeft;
    i16 delayStep;
    i16 waitFrames;
    i16 period;
    i16 periodLeft;
    i16 spare;
} TextState;

static __inline void InitTextStateFlags(TextState* state, b16 style, b16 delayOn) {
    state->flag0 = true;
    state->flag1 = style;
    state->delayOn = delayOn;
}

extern TextState g_textState;

i16 TickTextDelay(i16 skip);
void AdvanceTextDelay(void);
void ResetTextStateInstant(void);
void ResetTextStateDelayed(void);

i16 OpSetTextCharDelay(void);

i16 EnableTextDelay(void);

i16 DisableTextDelay(void);

i16 OpReplaceTextCharDelay(void);

i16 DisableTextDelaySkip(void);

i16 EnableTextDelaySkip(void);

void OpSetTextWaitFrames(void);

void SetTextTimedWait(i16 on);

void SetTextScrollMode(i16 on);

void SetTextPeriod(i16 window);

void ReloadTextPeriod(void);

void ClearTextPeriod(void);

void PushTextDelay(i16 on);
void PopTextDelay(void);
i16 TickTextPeriod(void);
i16 IsTextMessageHookEnabled(void);

#endif
