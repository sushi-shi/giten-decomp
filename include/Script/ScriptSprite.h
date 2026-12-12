#ifndef GITEN_SCRIPT_SCRIPTSPRITE_H
#define GITEN_SCRIPT_SCRIPTSPRITE_H

#include <EnumDomain.h>
#include <Ints.h>

// clang-format off
typedef enum SpritePlacementOverride {
    SPRITE_OVERRIDE_NONE = 0,
    SPRITE_OVERRIDE_IMAGE_SLOT_ONE = 1,
    SPRITE_OVERRIDE_IMAGE_SLOT_ZERO = 2,
    SPRITE_OVERRIDE_RAISE_MATCHING = 3,
    SPRITE_OVERRIDE_X40_Y240 = 4,
    SPRITE_OVERRIDE_X40_Y213 = 5,
    SPRITE_OVERRIDE_X40_Y225 = 6,
    SPRITE_OVERRIDE_X40_Y218 = 7,
    SPRITE_OVERRIDE_X40_Y230 = 8,
    SPRITE_OVERRIDE_X40_Y212 = 9
} SpritePlacementOverride;
// clang-format on

extern i8 g_shopKind;

b16 OpLoadSprite(void);

#endif
