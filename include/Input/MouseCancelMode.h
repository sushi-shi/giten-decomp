#ifndef GITEN_INPUT_MOUSECANCELMODE_H
#define GITEN_INPUT_MOUSECANCELMODE_H

#include <EnumDomain.h>

// Discard consumes both click latches without reporting cancellation. Accept
// also clears the selection, plays the cancel sound, and reports the click.
GZ_ENUM_BEGIN_SPLIT(MouseCancelMode, i16)
    MOUSE_CANCEL_DISCARD = 0,
    MOUSE_CANCEL_ACCEPT = 1
GZ_ENUM_END_SPLIT(MouseCancelMode)

#endif // GITEN_INPUT_MOUSECANCELMODE_H
