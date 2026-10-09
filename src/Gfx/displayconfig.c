// @identity-TODO: the owning TU is unproven; this unit holds one contiguous
// retail span until link-order evidence names it.

#include <rva.h>

#include <Gfx/DisplayConfig.h>

#define DISPLAY_CONFIG_GUID_SLOT 0
#define DISPLAY_CONFIG_AUTO_SELECT_SLOT 1
#define DISPLAY_CONFIG_VERSION_SLOT 2
#define DISPLAY_CONFIG_VALUE_COUNT 3
#define DISPLAY_CONFIG_VALUE_NAME_BYTES 16

DATA(0x000840e8)
DisplayConfig g_displayConfig = {0};

// The registry value names of the settings, in DisplayConfig's field order,
// each in a 16-byte slot.
DATA(0x0006a650)
static char s_configValueNames[DISPLAY_CONFIG_VALUE_COUNT][DISPLAY_CONFIG_VALUE_NAME_BYTES] =
    {"GUID", "AutoSelect", "Version"};

// Reads the display settings; any missing value (or another version) falls
// back to the defaults.
RVA(0x00045bb0, 0xe6)
i32 LoadDisplayConfig(DisplayConfig* config) {
    DWORD type = REG_BINARY;
    DWORD size = 2;
    HKEY key;
    b32 failed = true;
    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\ASCII\\GITEN_DDS", 0, KEY_QUERY_VALUE, &key)
        == ERROR_SUCCESS) {
        size = sizeof(config->version);
        if (RegQueryValueExA(
                key,
                s_configValueNames[DISPLAY_CONFIG_VERSION_SLOT],
                NULL,
                &type,
                &config->version,
                &size
            ) == ERROR_SUCCESS
            && config->version == DISPLAY_CONFIG_VERSION) {
            size = sizeof(GUID);
            if (RegQueryValueExA(
                    key,
                    s_configValueNames[DISPLAY_CONFIG_GUID_SLOT],
                    NULL,
                    &type,
                    (BYTE*)&config->driver,
                    &size
                )
                == ERROR_SUCCESS) {
                size = sizeof(config->autoSelect);
                if (RegQueryValueExA(
                        key,
                        s_configValueNames[DISPLAY_CONFIG_AUTO_SELECT_SLOT],
                        NULL,
                        &type,
                        &config->autoSelect,
                        &size
                    )
                    == ERROR_SUCCESS) {
                    failed = false;
                }
            }
        }
    }
    if (failed) {
        SetDefaultDisplayConfig(config);
    }
    // ABI constraint: retail closes even when RegOpenKeyExA did not set key.
    return RegCloseKey(key);
}

RVA(0x00045ca0, 0x32)
void SetDefaultDisplayConfig(DisplayConfig* config) {
    config->driver = GUID_NULL;
    config->autoSelect = 1;
    config->version = DISPLAY_CONFIG_VERSION;
}
