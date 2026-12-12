#ifndef GITEN_PLATFORM_IME_H
#define GITEN_PLATFORM_IME_H

#include <rva.h>

#include <Win32.h>

typedef BOOL(WINAPI* WinnlsEnableImeProc)(HWND window, BOOL enable);

class CIme {
public:
    CIme() {
        UINT mode = SetErrorMode(SEM_NOOPENFILEERRORBOX);
        m_user32 = LoadLibrary("USER32.DLL");
        SetErrorMode(mode);
        m_enable = NULL;
        if (m_user32 != NULL) {
            m_enable =
                reinterpret_cast<WinnlsEnableImeProc>(GetProcAddress(m_user32, "WINNLSEnableIME"));
        }
    }

    ~CIme() {
        if (m_user32 != NULL) {
            FreeLibrary(m_user32);
        }
    }

    BOOL Enable(HWND window, BOOL enable) {
        if (m_enable != NULL) {
            return m_enable(window, enable);
        }
        return false;
    }

private:
    WinnlsEnableImeProc m_enable;
    HMODULE m_user32;
};

extern CIme g_ime;

#endif
