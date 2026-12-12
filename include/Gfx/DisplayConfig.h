#ifndef GITEN_GFX_DISPLAYCONFIG_H
#define GITEN_GFX_DISPLAYCONFIG_H

#include <Win32.h>

#include <Ints.h>

#define DISPLAY_CONFIG_VERSION 4

typedef struct DisplayConfig {
    GUID driver;
    u8 autoSelect;
    u8 version;
} DisplayConfig;

#ifdef __cplusplus
extern "C" {
#endif

    extern DisplayConfig g_displayConfig;

    i32 LoadDisplayConfig(DisplayConfig* config);
    void SetDefaultDisplayConfig(DisplayConfig* config);

#ifdef __cplusplus
}
#endif

#endif
