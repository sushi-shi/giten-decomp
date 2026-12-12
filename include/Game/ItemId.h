#ifndef GITEN_GAME_ITEMID_H
#define GITEN_GAME_ITEMID_H

#include <EnumDomain.h>
#include <Ints.h>

// clang-format off
typedef enum ItemId {
    ITEM_ID_EMPTY = -1,
    ITEM_ID_NONE = 0,
    ITEM_WOUND_MEDICINE = 1,
    ITEM_KUSHINADA_JAR = 0x21,
    ITEM_SOMA_CUP = 0x24,
    ITEM_CORE_SHIELD = 0x71,
    ITEM_LOVER_RIGHT_LEG = 0xad,
    ITEM_LOVER_LEFT_LEG = 0xae,
    ITEM_LOVER_RIGHT_ARM = 0xaf,
    ITEM_LOVER_LEFT_ARM = 0xb0,
    ITEM_LOVER_CHEST = 0xb1,
    ITEM_LOVER_ABDOMEN = 0xb2,
    ITEM_LOVER_HEAD = 0xb3,
    ITEM_LOVER_HEART = 0xb4
} ItemId;
// clang-format on

#endif
