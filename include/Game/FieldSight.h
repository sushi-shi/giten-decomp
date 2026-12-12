#ifndef GITEN_GAME_FIELDSIGHT_H
#define GITEN_GAME_FIELDSIGHT_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/FieldActor.h>
#include <Game/GameState.h>
#include <Game/ViewDirection.h>
#include <Ints.h>
#include <Math/Vec3.h>

extern i16 g_actorId;
extern i16 g_targetId;

b16 PushPromptState(i16 sub, i16 x, i16 y, i16 z, i16 mode);

static __inline void PushFieldUsePrompt(void) {
    Vec3 position;
    CellToField(0, 0, FIELD_SUBCELL_CENTER, &position);
    PushPromptState(0, position.x, 0xba, position.z, 0);
}

void ScanSightRow(i16 x, i16 y, i16 step, i16 direction, i16* left, i16* right);

void TraceSight(i16 x, i16 y, i16 direction);

extern i16 g_viewFacing;
extern i16 g_viewLateral;
extern i16 g_viewDepth;

i16 GetLayerImageBand(i16 value);
u32 GetLayerFrame(u32 image, i16 a, i16 z);

i16 DistanceToParty(FieldActor* actor);

b16 IsCellInView(i16 x, i16 y);
i16 IsPartyInSight(i16 x, i16 y);

i16 CellCodeDiffers(i16 code, i16 x, i16 y);

void InvalidateSelectedHotspot(void);

typedef struct ImageRequest {
    i16 file;
    i16 variant;
    i32 flags;
    i32 extra;
} ImageRequest;

void* FreeImageFile(void* data);

u32 AllocLayerImage(void);

i16 GetPartyCellCode(void);

struct FieldObject;
void RefreshObjectDraw(
    i16 sprite,
    i16 x,
    i16 y,
    i16 depth,
    i16 force,
    struct FieldObject* object,
    u32 frame,
    i16 index
);

#endif
