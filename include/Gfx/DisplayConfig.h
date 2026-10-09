#ifndef GITEN_GFX_DISPLAYCONFIG_H
#define GITEN_GFX_DISPLAYCONFIG_H

#include <Win32.h>

#include <Ints.h>

#define DISPLAY_CONFIG_VERSION 4

// The registry record's chosen DirectDraw GUID and two byte values.
typedef struct DisplayConfig {
    GUID driver;
    // @identity-TODO: AutoSelect is loaded and defaults to one, but no reader
    // in this executable establishes what the byte controls.
    u8 autoSelect;
    u8 version;
} DisplayConfig;

#ifdef __cplusplus
extern "C" {
#endif

    // The settings WinMain loads; InitDirectDraw creates DirectDraw on their driver.
    extern DisplayConfig g_displayConfig;

    // Returns RegCloseKey's status, including after a failed key open.
    i32 LoadDisplayConfig(DisplayConfig* config);
    void SetDefaultDisplayConfig(DisplayConfig* config);

#ifdef __cplusplus
}
#endif

#endif // GITEN_GFX_DISPLAYCONFIG_H
