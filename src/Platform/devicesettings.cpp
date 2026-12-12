#include <rva.h>

#include <Platform/DeviceSettings.h>

#include <string.h>

DeviceSettings g_deviceSettings;

b32 LoadDeviceSettings(DeviceSettings* settings) {
    DWORD type = REG_BINARY;
    DWORD size = sizeof(DeviceSettings);
    HKEY key;
    char name[MAX_PATH];
    b32 loaded = false;
    if (RegOpenKeyEx(HKEY_CURRENT_USER, "Software\\ASCII\\GITEN_DDS", 0, KEY_QUERY_VALUE, &key)
        == ERROR_SUCCESS) {
        GetDeviceSettingsValueName(name);
        if (RegQueryValueEx(key, name, NULL, &type, reinterpret_cast<BYTE*>(settings), &size)
            == ERROR_SUCCESS) {
            loaded = true;
        }
        RegCloseKey(key);
    }
    return loaded;
}

void __fastcall GetDeviceSettingsValueName(char* name) {
    strcpy(name, "DevConfig");
}
