#ifndef GITEN_GAME_FIELDMAIN_H
#define GITEN_GAME_FIELDMAIN_H

#include <rva.h>

#include <EnumDomain.h>
#include <Enums.h>
#include <Game/BattleStat.h>
#include <Game/GameState.h>
#include <Game/MapArea.h>
#include <Game/ViewDirection.h>
#include <Game/WorldMap.h>
#include <Ints.h>

#include <stdio.h>

extern i32 g_rewardMacca;

typedef enum FieldPhase {
    FIELD_PHASE_LOAD_AREA = 0,
    FIELD_PHASE_ENTER_CELL = 1,
    FIELD_PHASE_EXPLORE = 2,
    FIELD_PHASE_CELL_EVENT = 3,
    FIELD_PHASE_RESUME = 4,
    FIELD_PHASE_RESUME_ALIAS = 5,
    FIELD_PHASE_ANALYZE = 6,
    FIELD_PHASE_END_EVENT = 7,
    FIELD_PHASE_FADE_TO_RETURN_POINT = 8,
    FIELD_PHASE_RETURN_TO_RETURN_POINT = 9,
    FIELD_PHASE_FADE_TO_WORLD_MAP = 10,
    FIELD_PHASE_CLOSE = 11
} FieldPhase;

b16 RunFieldExploration(void);

void SetReturnPoint(i16 area, i16 level, i16 x, i16 y, i16 direction);

void MovePartyTo(i16 x, i16 y, i16 direction);

i16 ExchangeSceneHold(i16 hold);
void MarkSceneDirty(void);

typedef enum ObjectEventState {
    OBJECT_EVENT_IDLE = 0,
    OBJECT_EVENT_RAISED = 1,
    OBJECT_EVENT_DONE = 2,
    OBJECT_EVENT_QUEUED = 3
} ObjectEventState;

typedef enum PartyMoveOutcome {
    PARTY_MOVE_IN_PROGRESS = 0,
    PARTY_MOVE_DONE = 1,
    PARTY_MOVE_BLOCKED = 2
} PartyMoveOutcome;

i16 AdvancePartyMove(i16 command);

void CommitPartyStep(void);

void SetPartyDirection(i32 direction);

void ResetLevelEvents(void);
b32 TestLevelEvent(i16 level);
b16 RaiseObjectEvent(i16 event, i16 queued);
i16 SaveFieldMemory(FILE* fp);
i16 LoadFieldMemory(FILE* fp);
void LoadFieldEventTable(void);

void MergeViewOcclusionMask(u8** table, i16 index, void* destination);
void BuildViewOcclusion(i16 x, i16 y, i16 direction, i16 unused);
void MarkVisibleFieldCells(i16 unused, i16 x, i16 y, i16 direction);
void MarkFieldViewCells(i16 unused, i16 x, i16 y, i16 direction);
i16 GetViewVisibility(i16 across, i16 along, i16 side);
extern u8 g_leftFrontWalls[4][3];
extern u8 g_rightFrontWalls[4][3];
extern u8 g_centerFrontWalls[5];
extern u8 g_leftSideWalls[5][3];
extern u8 g_rightSideWalls[5][3];

void SampleViewWalls(i16 x, i16 y, i16 direction);
void SelectFieldImageCache(i16 id, i16 variant);
void LoadFieldImage(i16 image, i16 variant, i16 mode);
void VisitVisibleCellWalls(i16 view, i16 across, i16 along, i16 direction, u16 cell);
void ResetFieldMemory(void);
void RequestReturnToCurrentCell(void);
void SetAreaFlagPreservation(i16 preserveAreaFlags, i16 preserveLevelFlags);
struct TreasureBox;
struct AreaNpc;
void StartBoxScene(struct TreasureBox* box);
void StartNpcScene(struct AreaNpc* npc);

void SetAnalyzeTarget(CharacterCore* target);
void StartActorScene(i16 scene, i16 entry, i16 index, FieldActor* actor);

u32 AddTrainingPoints(CharacterCore* character, i16 kind, i16 amount);

i16 GetSelectedHotspotObject(void);

void PlayWallEffect(void);
void SetSavedPoint(i16 x, i16 y, i16 direction);
void RestoreSavedPoint(void);
void FreeAutoMoves(void);
void ResetAutoMoves(void);
void GrowAutoMoves(i16 more);
void PushAutoMove(u8 move);
b16 HasAutoMoves(void);
u8 PopAutoMove(void);
i16 NextAutoMove(void);
i16 GetFieldExplorationActive(void);
i16 SetPendingSound(i16 sound);
void SetRoomRebuildRequest(i16 rebuild);
typedef struct ReturnPoint {
    i16 area;
    i16 level;
    i16 x;
    i16 y;
    i16 direction;
} ReturnPoint;

i16 GetReturnPoint(ReturnPoint* out);
b16 TickStepDamage(void);
i16 TickFieldSteps(void);

i16 TickPartySteps(void);

i16 PayStepUpkeep(void);
i16 AddHundredths(CharacterCore* character, i16 amount);
b16 DrainUpkeep(CharacterCore* hero, CharacterCore* member, i16 cost, i16 position);

#endif
