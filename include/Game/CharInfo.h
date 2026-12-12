#ifndef GITEN_GAME_CHARINFO_H
#define GITEN_GAME_CHARINFO_H

#include <EnumDomain.h>
#include <Game/Character.h>

typedef struct PartyMemberList {
    i16 count;
    i16 ids[1];
} PartyMemberList;

char* FormatFullName(char* buf, CharacterCore* character);
i32 GetRankScore(CharacterCore* character);
i16 CountRosterEntries(i16 all);
Character* FreeCharacterRecord(Character* character);
i16 FindRosterSlotIn(i16 id, i16 inParty);
CharacterCore* GetRosterCharacterById(i16 id, i16 inParty);
i16 TickActionWait(ActionWait* wait, i16 speed);
i16 TickPartyActionWaits(void);
typedef enum MemberPickState {
    MEMBER_PICK_READY = 0,
    MEMBER_PICK_CONDITION_BLOCKED = 1,
    MEMBER_PICK_ACTION_PENDING = 2
} MemberPickState;

i16 GetPickState(CharacterCore* character);
i16 FindReadyMember(i16 needMark);
PartyMemberList* ListPickableMembers(PartyMemberList* list, i16 max, i16 idleOnly);
typedef enum PoolStateKind {
    POOL_STATE_EMPTY = 0,
    POOL_STATE_PARTIAL = 1,
    POOL_STATE_FULL = 2
} PoolStateKind;

i16 FindMemberByPoolState(i16 start, i16 mode, i16 state, u8 pools);

i16 PoolState(CurMax* pool);

#endif
