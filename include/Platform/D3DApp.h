#ifndef GITEN_PLATFORM_D3DAPP_H
#define GITEN_PLATFORM_D3DAPP_H

#include <rva.h>

#include <Input/Mouse.h>
#include <Platform/DeviceSettings.h>
#include <Platform/Direct3D.h>

extern LPDIRECTDRAW2 g_ddraw2;
extern LPDIRECT3D2 g_d3d;
extern LPDIRECTDRAWSURFACE g_primarySurface;
extern LPDIRECTDRAWSURFACE g_zBuffer;

extern IDirect3DDevice2* g_screenDevice;

extern LPDIRECTDRAWSURFACE g_renderTarget;
extern IDirect3DViewport2* g_viewport;
extern IDirect3DViewport2* g_screenViewport;

extern DWORD g_redMask;
extern DWORD g_greenMask;
extern DWORD g_blueMask;

extern BOOL g_bilinearFiltering;

extern IUnknown* g_roomObject;

b32 InitDirectDraw(void);
void QueryD3DDevices(void);
DWORD __fastcall ZBufferDepth(D3DDEVICEDESC* desc);
b32 InitDirect3D(void);
b32 InitDirectSound(void);
b32 InitDirectInput(void);
void SetInputAcquired(BOOL acquire);
u8 PollMouseButtons(void);
void ClearScreenSurfaces(void);
void ReleaseDirectX(void);
b32 RestoreSurfaces(BOOL restore);
u16 ReadSurfacePixel16(LPDIRECTDRAWSURFACE surface, i32 x, i32 y, i32 rowWidth);

#define BLEND_MODE_ALPHA 2

#define PIXEL_BITS_16 16
#define CHANNEL_MASK_5BIT 0x1f

struct D3DDeviceInfo {
    u8 reserved1[0x38];
    DDCAPS driverCaps;
    DDCAPS helCaps;
    D3DDEVICEDESC halDesc;
    D3DDEVICEDESC mmxDesc;
    D3DDEVICEDESC rampDesc;
    u8 reserved2[0x1b4];
};

extern HINSTANCE g_instance;

#endif
