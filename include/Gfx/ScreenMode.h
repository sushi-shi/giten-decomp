#ifndef GITEN_GFX_SCREENMODE_H
#define GITEN_GFX_SCREENMODE_H

#include <rva.h>

void AllowImmediateInput(void);

void RefreshScreenMode(void);

void SaveScreenMode(void);

void RestoreScreenMode(void);

void RedrawFieldView(void);

#endif
