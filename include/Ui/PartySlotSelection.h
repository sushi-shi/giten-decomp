#ifndef GITEN_UI_PARTYSLOTSELECTION_H
#define GITEN_UI_PARTYSLOTSELECTION_H

#include <rva.h>

#include <EnumDomain.h>
#include <Enums.h>
#include <Game/GameState.h>
#include <Ints.h>

typedef enum PartySlotSelectionMode {
    PARTY_SLOT_REQUIRE_OCCUPIED = 0,
    PARTY_SLOT_ANY = 1,
    PARTY_SLOT_EXCLUDE_HUMANS = 2
} PartySlotSelectionMode;

#define FilterPartySlotSelection(slot, mode)                                                       \
    do {                                                                                           \
        if ((mode) == PARTY_SLOT_REQUIRE_OCCUPIED && GetPartySlot(slot) == PARTY_SLOT_EMPTY) {     \
            (slot) = PARTY_POSITION_NONE;                                                          \
        }                                                                                          \
        if ((mode) == PARTY_SLOT_EXCLUDE_HUMANS && GetPartySlot(slot) != PARTY_SLOT_EMPTY          \
            && GetPartyRosterId(slot) < HUMAN_ID_LIMIT) {                                          \
            (slot) = PARTY_POSITION_NONE;                                                          \
        }                                                                                          \
    } while (0)

typedef enum PartySlotPollResult {
    PARTY_SLOT_POLL_CANCELLED = -1,
    PARTY_SLOT_POLL_WAITING = 0,
    PARTY_SLOT_POLL_CONFIRMED = 1
} PartySlotPollResult;

i16 PollTextPartySlotSelection(i16 mode);

i16 PollPartySlotSelection(i16 mode);

void ClearPartySlotSelection(void);

#endif
