#ifndef GITEN_GAME_STATESTACK_H
#define GITEN_GAME_STATESTACK_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/GameStateId.h>
#include <Ints.h>

typedef struct GameState {
    i16 state;
    i16 phase;
    i16 step;
    i16 sub;
} GameState;

#define GAME_STATE_STACK_DEPTH 32

void ClearGameStateStack(void);
void SaveGameState(void);
void PopGameState(void);
i16 __fastcall SetGameState(i16 state);
i16 SetGamePhase(i16 phase);
i16 NextGamePhase(void);
i16 PrevGamePhase(void);
i16 SetGamePhaseKeepStep(i16 phase);
i16 PrevGamePhaseKeepStep(void);
i16 __fastcall SetGameStep(u16 step);
i16 NextGameStep(void);
i16 PrevGameStep(void);
i16 __fastcall SetGameSub(i16 sub);
i16 NextGameSub(void);
i16 PrevGameSub(void);
i16 GetGameState(void);
u16 GetGamePhase(void);
u16 GetGameStep(void);
u16 GetGameSub(void);
void __fastcall PushGameState(i16 state);

void ReturnFromGameState(void);

enum {
    SUBSTATE_FINISHED = -1,
    SUBSTATE_RUNNING = 0
};

i16 DispatchGameState(void);

#endif
