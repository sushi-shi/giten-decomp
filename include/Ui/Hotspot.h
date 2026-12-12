#ifndef GITEN_UI_HOTSPOT_H
#define GITEN_UI_HOTSPOT_H

#include <rva.h>

#include <Win32.h>

#include <EnumDomain.h>
#include <Ints.h>

typedef enum UiHotspotKind {
    HOTSPOT_TARGET = 1,
    HOTSPOT_NPC = 2,
    HOTSPOT_BOX = 3,
    HOTSPOT_NPC_HERE = 14,
    HOTSPOT_NPC_AHEAD = 15
} UiHotspotKind;

struct Texture;
typedef struct Hotspot {
    u32 kind;
    RECT rect;
    struct Texture* texture;
    void* data;
    i32 value;
    i32 targetX;
    i32 targetY;
} Hotspot;

extern Hotspot g_hotspots[64];

#define GetHotspot(index) (&g_hotspots[(index)])

extern u32 g_hotspotCount;

#define HOTSPOT_NONE (-1)
extern i32 g_selectedHotspot;

void ClearSelectedHotspot(void);
void SetSelectedHotspot(i32 index);
i16 GetSelectedHotspotValue(void);
i16 GetSelectedHotspotObject(void);
b16 HasHotspotTo(i16 x, i16 y);

i16 CountFieldObjects(void);

#endif
