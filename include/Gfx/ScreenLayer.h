#ifndef GITEN_GFX_SCREENLAYER_H
#define GITEN_GFX_SCREENLAYER_H

#include <rva.h>

#include <Win32.h>

#include <EnumDomain.h>
#include <Enums.h>
#include <Gfx/DDraw.h>

#define SCREEN_LAYER_COUNT 15

// clang-format off
typedef enum ScreenLayerSlot {
    SCREEN_LAYER_MENU_BAR = 0,
    SCREEN_LAYER_PANEL = 1,
    SCREEN_LAYER_ICON = 2,
    SCREEN_LAYER_MOON_PHASE = 3,
    SCREEN_LAYER_LOCATION = 4,
    SCREEN_LAYER_CURRENCY = 5,
    SCREEN_LAYER_AUTOMAP = 6,
    SCREEN_LAYER_NAVIGATION = 7,
    SCREEN_LAYER_NONPARTY_LAST = SCREEN_LAYER_NAVIGATION,
    SCREEN_LAYER_FIRST_PANEL = 8,
    SCREEN_LAYER_DEFAULT_VISIBLE_BEGIN = SCREEN_LAYER_ICON,
    SCREEN_LAYER_DEFAULT_VISIBLE_END = SCREEN_LAYER_FIRST_PANEL,
    SCREEN_LAYER_TEXT = 14,
    SCREEN_LAYER_NONE = SCREEN_LAYER_COUNT
} ScreenLayerSlot;
// clang-format on

#define PARTY_PANEL_COUNT 6

typedef struct ScreenLayer {
    b32 visible;
    i32 slot;
    i32 x;
    i32 y;
    DWORD bltFlags;
    RECT source;
    LPDIRECTDRAWSURFACE surface;
    LPDIRECTDRAWSURFACE canvas;
} ScreenLayer;

#define BlitScreenLayer(target, layer)                                                             \
    do {                                                                                           \
        if ((layer)->visible) {                                                                    \
            IDirectDrawSurface_BltFast(                                                            \
                (target),                                                                          \
                (layer)->x,                                                                        \
                (layer)->y,                                                                        \
                (layer)->surface,                                                                  \
                &(layer)->source,                                                                  \
                (layer)->bltFlags                                                                  \
            );                                                                                     \
            if ((layer)->canvas != NULL) {                                                         \
                IDirectDrawSurface_BltFast(                                                        \
                    (target),                                                                      \
                    (layer)->x,                                                                    \
                    (layer)->y,                                                                    \
                    (layer)->canvas,                                                               \
                    &(layer)->source,                                                              \
                    DDBLTFAST_SRCCOLORKEY                                                          \
                );                                                                                 \
            }                                                                                      \
        }                                                                                          \
    } while (0)

extern ScreenLayer* g_screenLayers[SCREEN_LAYER_COUNT];

#define ClearPanelLayerSurface()                                                                   \
    g_screenLayers[SCREEN_LAYER_PANEL]                                                             \
        ->surface->Blt(NULL, NULL, NULL, DDBLT_COLORFILL, &g_clearBltFx)

i16 IsPanelLayerVisible(void);

i16 GetShownPanelCharacter(void);

void ScreenToAutomapCell(i16* x, i16* y);

void CancelLayerDrag(void);

void ErasePictureSurface(i16 picture);

void ShowScreenLayer(i16 layer);

void ClearLayerSurface(i16 layer);

void ClearStatusPicture(void);

#endif
