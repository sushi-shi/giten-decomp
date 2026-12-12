#ifndef GITEN_PLATFORM_SCREENFADE_H
#define GITEN_PLATFORM_SCREENFADE_H

#include <rva.h>

#include <EnumDomain.h>
#include <Enums.h>

enum {
    SCREEN_FADE_TRANSPARENT_ALPHA = 0,
    SCREEN_FADE_OPAQUE_ALPHA = 255,
    SCREEN_FADE_ALPHA_STEP = 17
};

enum {
    SCREEN_FADE_WHITE_MODE_THRESHOLD = 4,
    SCREEN_FADE_BLACK_COMPONENT = 0,
    SCREEN_FADE_WHITE_COMPONENT = 255
};

// clang-format off
typedef enum ScreenFadeMode {
    SCREEN_FADE_NONE = 0,
    SCREEN_FADE_FROM_BLACK = 1,
    SCREEN_FADE_TO_BLACK = 2,
    SCREEN_FADE_FROM_WHITE = 5,
    SCREEN_FADE_TO_WHITE = 6
} ScreenFadeMode;
// clang-format on

#define IsScreenFadeIn(mode) ((mode) & 1)

#ifdef __cplusplus
extern "C" {
#endif

    void StartScreenFade(i16 mode, i16 framesPerAlphaStep);
    void StepScreenFade(void);
    i16 GetScreenFade(void);
    void FinishScreenFade(void);

#ifdef __cplusplus
}
#endif

#endif
