#ifndef GITEN_GAME_VIEWDIRECTION_H
#define GITEN_GAME_VIEWDIRECTION_H

#include <EnumDomain.h>
#include <Enums.h>

typedef enum ViewDirection {
    VIEW_NONE = -1,
    VIEW_NORTH = 0,
    VIEW_EAST = 1,
    VIEW_SOUTH = 2,
    VIEW_WEST = 3
} ViewDirection;

enum {
    VIEW_DIRECTION_COUNT = 4,
    VIEW_DIRECTION_MASK = 3,
    VIEW_DIRECTION_HALF_TURN = 2
};

#endif
