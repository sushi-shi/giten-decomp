#ifndef GITEN_PLATFORM_DEVICESETTINGS_H
#define GITEN_PLATFORM_DEVICESETTINGS_H

#include <rva.h>

#include <Platform/Direct3D.h>

struct D3DCaps {
    BOOL hardwareOnly;
    DWORD zBufferDepth[3];
    u8 bilinearFiltering[3];
    u8 dither[3];
    u8 blendMode[3];
    u8 reserved;
    DWORD driverCaps;
    DWORD surfaceCaps;
    D3DPRIMCAPS primCaps[3];
};
struct DeviceSettings {
    u8 prefix[16];
    D3DCaps caps;
};

extern DeviceSettings g_deviceSettings;

b32 LoadDeviceSettings(DeviceSettings* settings);
void __fastcall GetDeviceSettingsValueName(char* name);

#endif
