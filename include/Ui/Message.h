#ifndef GITEN_UI_MESSAGE_H
#define GITEN_UI_MESSAGE_H

#include <rva.h>

#include <Ints.h>

void PushTextWindowState(const char* text);
b16 RunTextWindowState(void);

void SetMessageLifetime(i16 ticks);
#define MESSAGE_HOLD_QUERY (-1)

i16 SetMessageHold(i16 hold);
i16 RefreshMessageWindow(void);
i16 StartMessageTimer(i16 ticks, b16 hold);
i16 OpenMessageText(void);
void TickMessageWindow(void);
b16 FinishMessageScene(void);

i16 OpenMessageWindow(void);

void ShowMessage(const char* text, i16 ticks);

i16 CloseMessageWindow(void);

void RunMessageScene(i16 scene, i16 entry, i16 ticks);

#endif
