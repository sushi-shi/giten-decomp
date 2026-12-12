#ifndef GITEN_TEXT_MENULINEFLAGS_H
#define GITEN_TEXT_MENULINEFLAGS_H

#include <EnumDomain.h>

typedef enum MenuLineFlags {
    MENU_LINE_NORMAL = 0,
    MENU_LINE_DISABLED = 0x1,
    MENU_LINE_UNCHOOSABLE = 0x2
} MenuLineFlags;

#endif
