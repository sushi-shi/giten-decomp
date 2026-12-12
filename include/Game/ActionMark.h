#ifndef GITEN_GAME_ACTIONMARK_H
#define GITEN_GAME_ACTIONMARK_H

#include <EnumDomain.h>

typedef enum ActionMark {
    ACTION_UNMARKED = 0,
    ACTION_MARKED = 1
} ActionMark;

enum {
    ACTION_WAIT_READY = 0,
    ACTION_WAIT_QUEUED = 1,
    ACTION_WAIT_RESET = 0xff,
    ACTION_WAIT_EXTENDED = 0x200
};

#endif
