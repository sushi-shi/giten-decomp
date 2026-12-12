#ifndef GITEN_GAME_FIELD_H
#define GITEN_GAME_FIELD_H

#include <rva.h>

#include <EnumDomain.h>
#include <Enums.h>
#include <Ints.h>

struct CharacterCore;

extern i16 g_fieldBattleActive;

void MarkFieldRefresh(void);
i16 ExchangeFieldOption(i16 option);
i16 SetFieldParams(i16 first, i16 second, i16 third);
typedef enum FieldMapMode {
    FIELD_MAP_INACTIVE = -1,
    FIELD_MAP_CELL_EVENT = 0,
    FIELD_MAP_SCRIPT_EVENT = 1
} FieldMapMode;

b16 IsFieldModeAtLeast(b16 anyMode);
i16 GetFieldMarker(void);
void SetFieldPair(i16 first, i16 second);
void EnterFieldMap(i16 map, i16 countA, i16 rateA, i16 countB, i16 rateB, i16 mode);
i16 GetFieldMap(void);
void SetFieldCounts(i16 countA, i16 countB);
i16 TickFieldCount(i16 side, b16 hold);
i32 ScaleByFieldRate(i16 first, i16 second, i32 value);
typedef enum FieldEncounterPhase {
    FIELD_ENCOUNTER_PHASE_ENTER = 0,
    FIELD_ENCOUNTER_PHASE_TURNS = 1,
    FIELD_ENCOUNTER_PHASE_BACK_OUT = 2,
    FIELD_ENCOUNTER_PHASE_REWARDS = 3,
    FIELD_ENCOUNTER_PHASE_LEVEL_UPS = 4,
    FIELD_ENCOUNTER_PHASE_ANALYZE = 5,
    FIELD_ENCOUNTER_PHASE_TEAR_DOWN = 6
} FieldEncounterPhase;

typedef enum FieldEncounterEntryStep {
    FIELD_ENCOUNTER_STEP_SETUP = 0,
    FIELD_ENCOUNTER_STEP_START = 1
} FieldEncounterEntryStep;

b16 RunFieldEncounter(void);
typedef enum FieldMapOutcome {
    FIELD_MAP_LOST = -1,
    FIELD_MAP_ENDED = 0,
    FIELD_MAP_WON = 1
} FieldMapOutcome;

i16 GetFieldEntryState(void);
void LeaveFieldMap(i16 result);

void ResetRosterFieldMarks(void);

b16 RunFieldState(void);

b16 ResetPartyTurnState(void);

void SpawnSecondGroupActor(i16 x, i16 y, b16 alternate);

i16 GetFacingWall(i16 map);

i16 FindFirstAblePartyMember(void);

void UpdatePartyActionWaits(void);
void TickPartyConditionActions(void);
void MarkActorActionReady(struct CharacterCore* actor);
i16 RunPartyTurn(i16 ticks);

i16 FindAbleHumanMember(void);

b32 IsPartyAt(i32 x, i32 y);

#endif
