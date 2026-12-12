#ifndef GITEN_GAME_WAITLOOP_H
#define GITEN_GAME_WAITLOOP_H

#include <rva.h>

#include <Ints.h>

b16 StepWaitState(void);
b16 RunScreenFadeState(void);
b16 RunMessageBoxState(void);

b16 PollIdle(i16 mode, i16 frames);

#endif
