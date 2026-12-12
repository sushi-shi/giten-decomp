#include <rva.h>

#include <Game/AbortFlag.h>
#include <Game/ActorFlag.h>
#include <Game/AreaMap.h>
#include <Game/AreaNpc.h>
#include <Game/FieldHud.h>
#include <Game/FieldObject.h>
#include <Game/FieldScreen.h>
#include <Game/FieldView.h>
#include <Game/Scene.h>
#include <Game/SceneHotspot.h>
#include <Gfx/Blit.h>
#include <Mem/Handle.h>
#include <Util/BitSet.h>

static SceneHotspot s_hotspots[32] = {0};

static i16 s_hotspotCount = 0;

static b16 s_abortPending = false;

i16 g_viewLateral;

i16 g_viewDepth;

i16 g_spriteOriginX;

i16 g_spriteOriginY;

i16 g_viewCellX;

i16 g_viewCellY;

i16 g_viewFacing;

i16 g_spriteClipRight;

i16 g_spriteClipBottom;

i16 g_spriteClipLeft;

i16 g_spriteClipTop;

b16 IsAbortPending(void) {
    return s_abortPending;
}

void SetAbortPending(b16 pending) {
    s_abortPending = pending;
}

void ClearSceneHotspots(void) {
    i16 count = s_hotspotCount;
    i16 i;
    s_hotspotCount = 0;
    for (i = 0; i < count; i++) {
        FreeHandle(s_hotspots[i].imageHandle);
    }
}

i16 AddSceneHotspot(void* object, i16 kind, SceneSprite* sprite) {
    if (s_hotspotCount >= SCENE_HOTSPOT_MAX_COUNT) {
        return SCENE_HOTSPOT_NONE;
    }
    s_hotspots[s_hotspotCount].object = object;
    s_hotspots[s_hotspotCount].kind = kind;
    switch (kind) {
        case 0:
        case 1:
        case SCENE_HOTSPOT_OBJECT:
        case SCENE_HOTSPOT_BOX:
        case 4:
        case 5:
            s_hotspots[s_hotspotCount].sprite = *sprite;
            s_hotspots[s_hotspotCount].imageHandle =
                CopySpriteBitmap(s_hotspots[s_hotspotCount].sprite.image);
            s_hotspots[s_hotspotCount].position.x = g_viewCellX;
            s_hotspots[s_hotspotCount].position.y = g_viewCellY;
            break;
    }
    return s_hotspotCount++;
}

b16 ExchangeAbortPending(b16 pending) {
    b16 prev = s_abortPending;
    s_abortPending = pending;
    return prev;
}

i16 CountHotspotsOfKind(i16 kind, b16 consume) {
    i32 count;
    i16 i;
    if (kind == SCENE_HOTSPOT_OBJECT && s_abortPending && consume) {
        count = -1;
    } else {
        count = 0;
        for (i = 0; i < s_hotspotCount; i++) {
            if (s_hotspots[i].kind == kind) {
                count++;
            }
        }
    }
    s_abortPending = false;
    return count;
}

i16 PickSceneHotspot(i16 x, i16 y) {
    SceneSprite sprite;
    i16 button = PollScenePointer(x, y, &x, &y);
    i16 index;
    if (button < 0) {
        return button;
    }
    for (index = s_hotspotCount - 1; index >= 0; index--) {
        if (s_hotspots[index].kind >= 0) {
            SpriteBitmap* image;
            i16 hit;
            sprite = s_hotspots[index].sprite;
            image = HandleReadPtr(s_hotspots[index].imageHandle);
            if (sprite.flags & SCENE_SPRITE_INTERACTIVE) {
                hit = TestSceneSpritePixel(
                    sprite.imageHandle,
                    image,
                    sprite.x,
                    sprite.y,
                    sprite.flags,
                    sprite.offsetX,
                    sprite.offsetY,
                    x,
                    y
                );
            } else {
                hit = 0;
            }
            if (hit > 0) {
                return (button << SCENE_HOTSPOT_INDEX_BITS) + index;
            }
        }
    }
    return SCENE_HOTSPOT_NONE;
}

i16 GetHotspotKind(i16 index) {
    return s_hotspots[index].kind;
}

SceneScript GetNpcScript(AreaNpc* npc) {
    SceneScript result;
    result.script = npc->script;
    result.entry = npc->entry;
    return result;
}

SceneScript BeginBoxScene(TreasureBox* box) {
    SceneScript result;
    result.script = box->dest[0];
    result.entry = box->dest[1];
    SetSceneCell(box);
    return result;
}

SceneScript GetHotspotScript(i16 index) {
    SceneScript result = {0, 0};
    if (s_hotspots[index].kind == SCENE_HOTSPOT_BOX) {
        TreasureBox* box =
            FindTreasureBoxAt(s_hotspots[index].sprite.cellX, s_hotspots[index].sprite.cellY, 1);
        if (box != NULL) {
            result.script = box->dest[0];
            result.entry = box->dest[1];
        }
    } else {
        result.script = s_hotspots[index].npc->script;
        result.entry = s_hotspots[index].npc->entry;
    }
    return result;
}

void DrawSceneObjects(i16 x, i16 y, i16 across, i16 along) {
    g_viewLateral = across;
    g_viewDepth = along;
    g_viewCellX = x;
    g_viewCellY = y;
    OffsetMapCoord(&g_viewCellX, &g_viewCellY, g_viewFacing, across, along);
    DrawFieldObjects();
    DrawAreaNpcs();
}

static __inline b32 IsSceneObjectVisible(void* object, i16 kind) {
    FieldObject* fieldObject = object;
    return (kind != SCENE_HOTSPOT_OBJECT
            || TestFieldObjectFlag(fieldObject, ACTOR_FLAG_INVISIBLE) != true)
           && !GetObjectsHidden();
}

i16 DrawSceneSprite(
    const i16 mode,
    SceneSprite* sprite,
    void* object,
    i16 kind,
    const i16 centered
) {
    i16 x;
    i16 y;
    if (sprite == NULL || object == NULL) {
        return SCENE_HOTSPOT_NONE;
    }
    x = sprite->x;
    y = sprite->y;
    if (mode == 0) {
        if (IsSceneObjectVisible(object, kind)) {
            BlitObjectSprite(
                sprite->image,
                sprite->imageHandle,
                x,
                y,
                g_spriteOriginX,
                g_spriteOriginY,
                g_spriteClipLeft,
                g_spriteClipTop,
                g_spriteClipRight,
                g_spriteClipBottom,
                sprite->flags,
                sprite->offsetX,
                sprite->offsetY
            );
        }
        sprite->flags |= SCENE_SPRITE_INTERACTIVE;
    } else {
        if (centered) {
            if (sprite->flags & SCENE_SPRITE_FLIP_X) {
                x = -1 - x;
            }
            if (sprite->flags & SCENE_SPRITE_FLIP_Y) {
                y = -1 - y;
            }
            x += 40;
            y += 112;
        } else {
            if (sprite->flags & SCENE_SPRITE_FLIP_X) {
                x = 79 - x;
            }
            if (sprite->flags & SCENE_SPRITE_FLIP_Y) {
                y = 399 - y;
            }
        }
        x += sprite->offsetX;
        y += sprite->offsetY;
        if (IsSceneObjectVisible(object, kind)) {
            BlitSceneSprite(
                sprite->image,
                sprite->imageHandle,
                x,
                y,
                g_spriteOriginX,
                g_spriteOriginY,
                g_spriteClipLeft,
                g_spriteClipTop,
                g_spriteClipRight,
                g_spriteClipBottom,
                sprite->flags
            );
        }
    }
    return AddSceneHotspot(object, kind, sprite);
}

i16 GetHotspotObjectSlot(i16 index) {
    return s_hotspots[index].fieldObject->slot;
}

SceneSprite* GetHotspotSprite(i16 index) {
    return &s_hotspots[index].sprite;
}

i16 PollScenePointer(i16 x, i16 y, i16* pointX, i16* pointY) {
    return 0;
}
