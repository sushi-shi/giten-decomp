#ifndef GITEN_GFX_RENDER_H
#define GITEN_GFX_RENDER_H

#include <rva.h>

#include <EnumDomain.h>
#include <Ints.h>

typedef enum RenderMode {
    RENDER_MODE_EVENT = 0,
    RENDER_MODE_VIEW = 1,
    RENDER_MODE_SCENE = 2,
    RENDER_MODE_VIEW_FRAME = 3,
    RENDER_MODE_PICTURE = 4,
    RENDER_MODE_PANEL = 5,
    RENDER_MODE_FIELD = 6,
    RENDER_MODE_BLANK = 7,
    RENDER_MODE_STATUS = 8,
    RENDER_MODE_LAYERS = 9,
    RENDER_MODE_SAVE = 15
} RenderMode;

extern i16 g_renderMode;

typedef enum BlankRenderStep {
    BLANK_STEP_NONE = 0,
    BLANK_STEP_FIRST = 1,
    BLANK_STEP_SECOND = 2
} BlankRenderStep;

void SetSceneRenderMode(void);

void SetBlankRenderMode(void);

void SetViewRenderMode(void);

void SetPanelRenderMode(void);

void SetStatusRenderMode(void);

void StepBlankRenderMode(void);

i16 GetRenderMode(void);

#endif
