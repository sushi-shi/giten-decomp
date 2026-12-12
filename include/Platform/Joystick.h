#ifndef GITEN_PLATFORM_JOYSTICK_H
#define GITEN_PLATFORM_JOYSTICK_H

#include <rva.h>

#include <Ints.h>

#define JOY_UP 0x01
#define JOY_DOWN 0x02
#define JOY_LEFT 0x04
#define JOY_RIGHT 0x08
#define JOY_BUTTON_SHIFT 4

#define JOY_SIDESTEP (4 << JOY_BUTTON_SHIFT)

struct JoystickState {
    u32 buttons;
    i32 x;
    i32 y;
    i32 z;
    i32 r;
    i32 xHalf;
    i32 yHalf;
    i32 zHalf;
    i32 rHalf;
};

struct JoystickRange {
    i32 xCenter;
    i32 xHalf;
    i32 yCenter;
    i32 yHalf;
    i32 zCenter;
    i32 zHalf;
    i32 rCenter;
    i32 rHalf;
};

#define SetJoystickAxisRange(center, half, minimum, maximum)                                       \
    do {                                                                                           \
        (half) = ((maximum) - (minimum)) / 2;                                                      \
        (center) = (minimum) + (half);                                                             \
    } while (0)

struct JoystickKey {
    u32 bit;
    i32 key;
};

extern JoystickKey g_joystickKeys[8];

void InitJoystick(void);
u32 ReadJoystick(JoystickState* state);

#endif
