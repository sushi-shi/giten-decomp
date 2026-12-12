#ifndef GITEN_GAME_PARTY_H
#define GITEN_GAME_PARTY_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/Character.h>
#include <Ints.h>

Character* SetRosterEntry(i16 slot, Character* character);
i16 GetRosterId(i16 slot);
i16 GetEquipItem(const CharacterCore* character, i16 part);
void SetPartySlot(i16 index, i16 slot);
void ClearPartyPosition(i16 index);
void RemoveFromParty(i16 slot);
i16 CountPartyMembers(i16 skipDisabled);
i16 FindRosterSlotById(i16 id);

i16 FindPartyPositionOfId(i16 id);

static __inline b32 RosterContainsId(i16 id) {
    return FindRosterSlotById(id) != ROSTER_SLOT_NONE;
}

i16 RosterSlotOfId(i16 id);
b16 SortRoster(void);
typedef enum RosterMemberFilter {
    ROSTER_FILTER_PARTY = 1,
    ROSTER_FILTER_RESERVE = 2,
    ROSTER_FILTER_BOTH = ROSTER_FILTER_PARTY | ROSTER_FILTER_RESERVE
} RosterMemberFilter;

i16 FilterPartyMember(i16 slot, i16 mode);
i16 DamageParty(i16 amountOrPercent, b16 skipNewton);
i16 HealParty(i16 amountOrPercent);
Character* CopyCharacter(Character* src, Character* dst);
i32 AddMacca(CharacterCore* character, i32 amount);
i32 AddMagnetite(CharacterCore* character, i32 amount);
i16 CompareMacca(i16 who, i32 amount);
i16 GetPartyMemberId(i16 index);
void SwapPartySlots(i16 a, i16 b);
void LoadEquipTable(void);
i16 AddToRoster(Character* character);
i16 RemoveFromRoster(i16 slot);
i16 AddToParty(i16 slot);

i16 EquipPartOfItem(const struct ItemRecord* item);

void ChangePool(CurMax* pool, i32 amount);

b16 CanGroupEquip(i16 group, i16 item);
i16 GetGunAmmoType(const CharacterCore* character);
i16 CanEquipItem(const CharacterCore* character, i16 item);
void NormalizeEquipSlots(CharacterCore* character);
void NormalizeItemSlot(ItemSlot* slot);

ItemSlot GetRosterEquipSlot(i16 slot, i16 part);

ItemSlot SwapEquipSlot(i16 slot, ItemSlot item, i16* result);
ItemSlot EquipItem(i16 slot, ItemSlot item, i16 detail, i16 index);

i16 SetEquipSlot(i16 slot, i16 part, ItemSlot item, i16 check);

#endif
