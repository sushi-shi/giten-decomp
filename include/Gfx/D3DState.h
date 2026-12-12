#ifndef GITEN_GFX_D3DSTATE_H
#define GITEN_GFX_D3DSTATE_H

#include <Win32.h>

#include <Enums.h>

#include <d3d.h>

extern IDirect3DDevice2* g_d3dDevice;

#define SetDeviceAlphaBlend(device, enabled)                                                       \
    do {                                                                                           \
        IDirect3DDevice2_SetRenderState((device), D3DRENDERSTATE_ALPHABLENDENABLE, (enabled));     \
        IDirect3DDevice2_SetRenderState((device), D3DRENDERSTATE_STIPPLEDALPHA, !(enabled));       \
    } while (0)

#define SetTextureFiltering(filter)                                                                \
    do {                                                                                           \
        IDirect3DDevice2_SetRenderState(g_d3dDevice, D3DRENDERSTATE_TEXTUREMAG, filter);           \
        IDirect3DDevice2_SetRenderState(g_d3dDevice, D3DRENDERSTATE_TEXTUREMIN, filter);           \
    } while (0)

extern DDPIXELFORMAT g_textureFormat;

// clang-format off
typedef enum D3DDeviceKind {
    D3D_DEVICE_HAL = 0,
    D3D_DEVICE_MMX = 1,
    D3D_DEVICE_RAMP = 2
} D3DDeviceKind;
// clang-format on

extern D3DDeviceKind g_deviceType;

#endif
