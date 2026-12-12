#ifndef GITEN_UI_MENUSTEP_H
#define GITEN_UI_MENUSTEP_H

#include <Enums.h>

typedef enum MenuStateStep {
    MENU_STEP_OPEN = 0,
    MENU_STEP_CLOSE = 1,
    MENU_STEP_RUN = 2,
    MENU_STEP_PICK_FIRST = 3
} MenuStateStep;

typedef enum DebugMenuRow {
    DEBUG_ROW_BGM = 0,
    DEBUG_ROW_SE = 1,
    DEBUG_ROW_MAGIC_EFFECT = 2,
    DEBUG_ROW_DESTROY_ALL_DEMONS = 4,
    DEBUG_ROW_GET_ITEMS = 7,
    DEBUG_ROW_CHANGE_STATS = 8,
    DEBUG_ROW_MOVE_3D = 9,
    DEBUG_ROW_CHANGE_FLAGS = 10,
    DEBUG_ROW_SAVE = 11,
    DEBUG_ROW_LOAD = 12,
    DEBUG_ROW_CHECK_DATA = 13
} DebugMenuRow;

typedef enum DebugMagicRow {
    DEBUG_MAGIC_ROW_PLUS_1 = 0,
    DEBUG_MAGIC_ROW_MINUS_1 = 1,
    DEBUG_MAGIC_ROW_PLUS_10 = 2,
    DEBUG_MAGIC_ROW_MINUS_10 = 3,
    DEBUG_MAGIC_ROW_PLUS_100 = 4,
    DEBUG_MAGIC_ROW_MINUS_100 = 5,
    DEBUG_MAGIC_ROW_DISTANCE = 6,
    DEBUG_MAGIC_ROW_RUN = 7
} DebugMagicRow;

typedef enum SystemMenuRow {
    SYSTEM_ROW_AUTO_MAPPING = 0,
    SYSTEM_ROW_AUTO_NAVIGATION = 1,
    SYSTEM_ROW_QUIT = 2,
    SYSTEM_ROW_DEBUG = 3
} SystemMenuRow;

typedef enum DdsMenuRow {
    DDS_ROW_CALL = 0,
    DDS_ROW_RETURN = 1,
    DDS_ROW_PURGE = 2
} DdsMenuRow;

#endif
