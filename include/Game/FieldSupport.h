#ifndef GITEN_GAME_FIELDSUPPORT_H
#define GITEN_GAME_FIELDSUPPORT_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/AutomapMark.h>
#include <Ints.h>
#include <Platform/ScreenFade.h>
#include <Script/ScriptBlock.h>

extern i16 g_tickElapsed;

extern i16 g_pendingTalk;

void ReleaseFieldImage(void);

void SetEncounterPending(void);

void ClearEncounterPending(void);

i16 GetEncounterPending(void);

b16 ExchangeCommandRowHitTestSkip(b16 skipped);

b16 ExchangeCommandRowChecked(b16 checked);

void SetFieldRenderMode(void);

i16 SetInfoBarLayout(i16 layout);

void ClearSceneSurfaces(void);

void HideScreenLayer(i16 layer);

b16 RollProximityEvent(void);

void MarkLevelEvent(i16 level);

void QueueObjectEvent(i16 event);

i16 HasQueuedObjectEvents(void);

i16 GetMapCellCode(i16 x, i16 y);

i16 IsObjectCell(i16 code);

void MarkMapCell(i16 kind, i16 x, i16 y);

void DeferObjectRemoval(void);

u32 DropLayerImage(u32 image);

void RequestObjectRedraw(i16 index, i16 x, i16 y);

#endif
