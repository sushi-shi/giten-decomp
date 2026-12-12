#ifndef GITEN_GAME_POOL_H
#define GITEN_GAME_POOL_H

#include <EnumDomain.h>
#include <Game/PoolFillMode.h>
#include <Ints.h>
#include <Util/CurMax.h>

void ChangePool(CurMax* pool, i32 amount);

i16 FillPool(CurMax* pool, i32 amount, i16 mode);

#endif
