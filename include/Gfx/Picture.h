#ifndef GITEN_GFX_PICTURE_H
#define GITEN_GFX_PICTURE_H

#include <Win32.h>

#include <Enums.h>
#include <Ints.h>

// clang-format off
typedef enum EventCursorPicture {
    EVENT_CURSOR_DELAY_EXCLUSIVE_BEGIN = 0x50d6,
    EVENT_CURSOR_DELAY_END = 0x50e5,
    EVENT_CURSOR_DELAY_SINGLE = 0x5099,
    EVENT_CURSOR_ACTIVE_EXCLUSIVE_BEGIN = 0x50cf,
    EVENT_CURSOR_ACTIVE_END = 0x50d7,
    EVENT_CURSOR_ACTIVE_ALT_EXCLUSIVE_BEGIN = 0x507f,
    EVENT_CURSOR_ACTIVE_ALT_END = 0x5090,
    EVENT_CURSOR_ACTIVE_SINGLE = 0x50f6
} EventCursorPicture;

typedef struct Picture {
    b32 visible;
    RECT rect;
    LPDIRECTDRAWSURFACE surface;
    u32 id;
    i32 surfaceWidth;
    i32 surfaceHeight;
} Picture;
// clang-format on

#define BlitPicture(destination, x, y, picture, flags)                                             \
    (destination)->BltFast((x), (y), (picture)->surface, &(picture)->rect, (flags))

#define GetPictureSurfaceWidth(picture) ((picture)->surfaceWidth)
#define GetPictureSurfaceHeight(picture) ((picture)->surfaceHeight)

extern Picture g_statusPicture;

extern Picture g_commandBarPicture;

extern Picture g_titleMenuPicture;

extern Picture g_iconStagingPicture;

#endif
