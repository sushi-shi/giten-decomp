#ifndef GITEN_GAME_FIELDSCREEN_H
#define GITEN_GAME_FIELDSCREEN_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/CellCode.h>
#include <Game/FieldObject.h>
#include <Game/GameState.h>
#include <Game/ViewDirection.h>

i16 ExchangeFieldActivity(i16 activity);
i16 GetFieldActivity(void);

b16 CanCharacterOpenAutomap(CharacterCore* character);
i16 PickAnalyzeTarget(void);

void RequestFieldRefresh(void);
void RefreshFieldScene(void);
i16 ExchangeViewHold(i16 hold);
void ResetFieldCursors(void);
void FieldScreenNop(i16 unused);

void InitFieldPanels(void);

b16 UpdateFieldScreen(i16 force);

static __inline b16 FlushFieldScreen(void) {
    FlushObjectRedraws();
    return UpdateFieldScreen(false);
}

typedef enum FieldMenuMode {
    FIELD_MENU_ALL = 0,
    FIELD_MENU_NO_SKILL_ITEM_FIGHT = 1,
    FIELD_MENU_NO_FIGHT_TALK_MAPPING = 2,
    FIELD_MENU_NO_SKILL_ITEM_FIGHT_MAPPING = 3
} FieldMenuMode;

void SetFieldMenuMode(i16 mode);

void SaveReturnPoint(void);

void StoreReturnPointInLeader(void);

void SaveExitAdjacentPoint(void);

i16 FindExitDirection(i16 x, i16 y);

i16 RunPendingTalk(void);

void PollFieldCommand(void);

void CancelFieldMap(void);

void RunCellEvent(void);

void RunCellTrap(i16 mode, i16 x, i16 y);

void FreeFieldImageCache(void);

i16 AreObjectsHidden(i16 view, i16 across, i16 along, i16 side);

void TrackWorldMapCursor(i16 layer);

MapCoord GetMouseTravelCell(void);

void RevealAutomapRoom(i16 x, i16 y);

void LoadCommandMenuImage(void);

void FreeCommandMenuImage(void);

i16 GetObjectsHidden(void);
b16 ExchangeObjectsHidden(b16 hidden);

void FreeEffectFrames(void);

void FreeEffectBackdrop(void);

void ClearFieldPanelSelection(void);

i16 SetSubscreenActive(i16 active);

void LoadFieldMessages(void);

typedef struct FieldMessageOffsets {
    u16 count;
    u16 offsets[96];
} FieldMessageOffsets;

typedef struct FieldMessage {
    u8 prefix;
    char text[];
} FieldMessage;

FieldMessage* GetFieldMessage(i16 code);
b16 DrawFieldMessage(i16 code, i16 band, i16 marked);

void ResetSubscreen(void);

#endif
