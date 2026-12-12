#ifndef GITEN_GAME_TREASUREBOX_H
#define GITEN_GAME_TREASUREBOX_H

#include <rva.h>

#include <Game/AreaMap.h>
#include <Ints.h>
#include <Script/EventFlags.h>

#define TREASURE_BOX_END 0xff

static __inline b32 IsTreasureBoxOpen(TreasureBox* box) {
    return IsEventFlagSet(box->flagBank, box->flagIndex) != false;
}

void PrepareViewedTreasureBox(void);
void EvaluateHotspotTreasureFrame(i32 index);
void OpenTreasureBox(TreasureBox* box);
u16 RotateByDirection(u16 mask, i16 direction);

#endif
