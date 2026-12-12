#ifndef GITEN_GAME_CLICKWAIT_H
#define GITEN_GAME_CLICKWAIT_H

#include <EnumDomain.h>
#include <Ints.h>

enum {
    CLICK_WAIT_CANCELLED = -1
};

i16 TakeClickUnlessCancel(i16 command);

#endif
