#ifndef GITEN_GAME_GAMELOOP_H
#define GITEN_GAME_GAMELOOP_H

#include <rva.h>

#include <Ints.h>

extern i16 g_featureMask;

b16 InitGameData(void);
void ResetGameSession(void);
b16 StartGame(void);

void ClearScriptVars(void);
i16 SetLongFrame(i16 longFrame);

extern i16 g_quitRequest;

b16 TickGameTasks(void);
i16 StepGame(void);

#endif
