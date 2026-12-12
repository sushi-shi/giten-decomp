#ifndef GITEN_GAME_EQUIPEFFECT_H
#define GITEN_GAME_EQUIPEFFECT_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/Character.h>

typedef enum EquipmentEffectTiming {
    EQUIP_EFFECT_STAT_UPDATE = 0,
    EQUIP_EFFECT_ACTION = 1,
    EQUIP_EFFECT_STEP_TICK = 2,
} EquipmentEffectTiming;
void ApplyItemCurse(CharacterCore* character, i16 item, i16 timing);
void ApplyEquipmentEffects(CharacterCore* character, i16 timing);

#endif
