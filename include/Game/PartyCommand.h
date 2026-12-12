#ifndef GITEN_GAME_PARTYCOMMAND_H
#define GITEN_GAME_PARTYCOMMAND_H

#include <rva.h>

#include <EnumDomain.h>
#include <Enums.h>
#include <Gfx/ScreenSave.h>
#include <Ints.h>

typedef enum PartyCommandPhase {
    PARTY_COMMAND_WAIT_MEMBER = 0,
    PARTY_COMMAND_PREPARE_MEMBER = 1,
    PARTY_COMMAND_PICK_ACTION = 2,
    PARTY_COMMAND_PICK_TARGET = 3,
    PARTY_COMMAND_CONFIRM = 4,
    PARTY_COMMAND_PICK_SUMMON_POSITION = 5
} PartyCommandPhase;

#define ACTOR_COMMAND_COUNT 8
#define ACTOR_COMMAND_MENU_ROWS (ACTOR_COMMAND_COUNT + 1)

i16 PrepareMemberPickTarget(i16 id);

typedef enum ReachTestMode {
    REACH_VERTICAL_OR_OCCUPIED = 0,
    REACH_SHARED_PARTY_CELL = 1
} ReachTestMode;

b16 HasObjectInReach(i16 mode, i16 first, i16 second);

typedef enum TargetPickKind {
    TARGET_PICK_FIELD_OBJECT = 1,
    TARGET_PICK_PARTY_SLOT = 2,
    TARGET_PICK_ROSTER_LIST = 4
} TargetPickKind;

typedef enum TargetPickResult {
    TARGET_PICK_CANCELLED = -1,
    TARGET_PICK_WAITING = 0,
    TARGET_PICK_SELECTED = 1
} TargetPickResult;

i16 RunPickTargetWindow(i16 minimumRange, i16 maximumRange, i16 kind, i16 id);
b16 PickFieldObjectTarget(i16 minimumRange, i16 maximumRange);
i16 PickPartySlotTarget(i16 minimumRange, i16 mode);

extern i32 g_pickScreenSave[SCREEN_SAVE_STORAGE_DWORDS];

i16 RunPartyCommandInput(void);

#endif
