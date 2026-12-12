#include <rva.h>

#include <Game/GameLoop.h>
#include <Game/ModeFlags.h>

static i16 s_modeFlags = 0x80;

i16 TestFeatureMask(i16 bits) {
    return g_featureMask & bits;
}

i16 TestModeFlags(i16 bits) {
    return bits & s_modeFlags;
}

i16 SetModeFlags(i16 bits) {
    return s_modeFlags |= bits;
}

i16 ClearModeFlags(i16 bits) {
    return s_modeFlags &= ~bits;
}
