#ifndef GITEN_GAME_GAMESTATE_H
#define GITEN_GAME_GAMESTATE_H

#include <EnumDomain.h>
#include <Game/Character.h>
#include <Game/MapArea.h>
#include <Game/MapCoord.h>
#include <Game/ViewDirection.h>
#include <Ints.h>

typedef struct MapPosition {
    i16 x;
    i16 y;
    i16 direction;
    u8 pad06;
    u8 area;
    u8 level;
    u8 pad09;
} MapPosition;

typedef enum FieldMoveState {
    FIELD_MOVE_IDLE = 0,
    FIELD_MOVE_STEPPING = 1,
    FIELD_MOVE_TURNING = 2
} FieldMoveState;

typedef struct FieldState {
    MapPosition pos;
    i16 moveState;
    i16 moveCommand;
    i16 turnsLeft;
} FieldState;

typedef struct FieldStatus {
    i16 rosterCapacity : 14;
    i16 automapFixed : 1;
    i16 navigationFixed : 1;
} FieldStatus;

#define PARTY_SIZE 6
#define PARTY_ROW_SIZE 3
#define ROSTER_SIZE 32
#define ROSTER_LEADER 0
#define PARTY_SLOT_EMPTY (-1)
#define ROSTER_SLOT_NONE (-1)
#define PARTY_POSITION_NONE (-1)
#define CHARACTER_ID_NONE (-1)

typedef struct Party {
    FieldState field;
    i16 savedDirection;
    i16 slots[PARTY_SIZE];
    FieldStatus status;
    Character* roster[ROSTER_SIZE];
} Party;

extern Party g_party;

#define PartySlotAt(index) (g_party.slots[(index)])

#define RosterMemberAt(slot) (g_party.roster[(slot)])

void InitNewGame(void);

typedef enum MapValueSelector {
    MAP_VALUE_AREA = 0,
    MAP_VALUE_LEVEL = 1,
    MAP_VALUE_X = 2,
    MAP_VALUE_Y = 3
} MapValueSelector;

i16 GetMapValue(i16 which);
MapPosition* GetMapPosition(void);
u8 GetMapArea(void);
u8 GetMapLevel(void);
MapCoord GetMapCoord(void);
CharacterCore* AsCharacter(Character* character);
CharacterCore* GetRosterCharacter(i16 slot);
i16 FindPartySlot(i16 slot);
ItemSlot GetEquipSlot(const CharacterCore* character, i16 part);
Character* GetRosterEntry(i16 slot);
i16 GetPartySlot(i16 index);
i16 GetRosterCapacity(void);

i16 ExchangePartySlot(i16 index, i16 slot);
Character* GetPartyEntry(i16 index);
CharacterCore* GetPartyCharacter(i16 index);
Character* GetRosterLeader(void);

Character* GetCharacterById(i16 id);

i16 IsPartyMemberFallen(i16 index);

i16 GetPartyRosterId(i16 index);

i16 FindEmptySlot(b16 inParty);

i16 TickPartyConditions(void);

void ResetRosterBattleState(void);

void ResetRosterStatModifiers(void);

void ClearRosterConditions(void);

i16 CountFallenHumans(void);

i16 ProcessPartyCasualties(void);

#endif
