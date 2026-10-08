#ifndef GITEN_UTIL_BITMASK_H
#define GITEN_UTIL_BITMASK_H

#include <Ints.h>

#include <limits.h>

extern const u8 g_msbBitMasks[CHAR_BIT];

#define GetMsbBitMask(index) (g_msbBitMasks[(index) & (CHAR_BIT - 1)])

#endif // GITEN_UTIL_BITMASK_H
