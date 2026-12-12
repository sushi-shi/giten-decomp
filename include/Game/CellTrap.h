#ifndef GITEN_GAME_CELLTRAP_H
#define GITEN_GAME_CELLTRAP_H

#include <Game/AreaMap.h>

typedef union MapCell {
    CellHead head;
    WarpCell warp;
    BattleCell battle;
    LinkCell link;
    ObjectCell object;
    ExitCell exit;
    TreasureBox box;
    DoorCell door;
} MapCell;

i32 GetCellTrapDamage(ExitCell* cell, i16 maxHp);

#endif
