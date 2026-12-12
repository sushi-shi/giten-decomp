#ifndef GITEN_GAME_SPECIALITEMS_H
#define GITEN_GAME_SPECIALITEMS_H

#include <Ints.h>

typedef struct TimedItemFlag {
    i16 bank;
    i16 index;
} TimedItemFlag;

i16 StampSpecialItem(i16 item);

i16 ExpireSpecialItem(i16 item);

i16 IsSpecialItemExpired(i16 item);

i16 ExpireSpecialItems(void);

#endif
