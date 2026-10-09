#ifndef GITEN_GAME_FUSIONSCREEN_H
#define GITEN_GAME_FUSIONSCREEN_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/Character.h>
#include <Game/Fusion.h>
#include <Gfx/Palette.h>
#include <Gfx/ScreenSave.h>
#include <Ui/MenuBox.h>

// @identity-TODO: screen-save storage passed to the disabled Windows API;
// its original slot roles are unproved.
extern i32 g_fusionPreviewSave[SCREEN_SAVE_STORAGE_DWORDS];
// Text buffers used by the fusion screen.
extern char g_fusionNameBuffer[128];
extern char g_fusionMissingRace[];
extern char g_fusionMissingName[];
extern PaletteState* g_fusionPaletteState;
extern i16 g_fusionFirstSlot;
extern i16 g_fusionSecondSlot;
extern i16 g_fusionThirdSlot;
// The current fusion result's demon (initially -1).
extern i16 g_fusionResult;

void AcquireFusionSelectionMode(void);
void ReleaseFusionSelectionResources(void);
void ResetThirdFusionSlot(void);
i16 GetFirstFusionSlot(void);
i16 GetSecondFusionSlot(void);
i16 GetThirdFusionSlot(void);
// Exceptional results sent to the fusion script; nonnegative results use
// FusionSummaryKind values.
GZ_ENUM_BEGIN_SPLIT(FusionResultStatus, i16)
    FUSION_RESULT_OVER_LEVEL = -3,
    FUSION_RESULT_ALREADY_IN_ROSTER = -2
GZ_ENUM_END_SPLIT(FusionResultStatus)
i16 GetFusionResultKind(void);
// Row IDs returned by the fusion summary pager's panel.
GZ_ENUM_BEGIN_SPLIT(FusionPagerButton, i16)
    FUSION_PAGER_NONE = -1,
    FUSION_PAGER_PREVIOUS = 0,
    FUSION_PAGER_NEXT = 1
GZ_ENUM_END_SPLIT(FusionPagerButton)
GZ_ENUM_BEGIN_SPLIT(FusionPickerState, i16)
    FUSION_PICKER_CANCELLED = -2,
    FUSION_PICKER_SELECTED = -1,
    FUSION_PICKER_OPEN = 0,
    FUSION_PICKER_POLL = 1,
    FUSION_PICKER_CLOSE = 2,
    FUSION_PICKER_PREVIEW = 3
GZ_ENUM_END_SPLIT(FusionPickerState)

GZ_ENUM_RETURN(FusionPickerState, i16) RunFirstFusionPicker(GZ_ENUM_PARAM(FusionPickerState, i16) step, i16 triple);
GZ_ENUM_RETURN(FusionPickerState, i16) RunSecondFusionPicker(GZ_ENUM_PARAM(FusionPickerState, i16) step);
GZ_ENUM_RETURN(FusionPickerState, i16) RunThirdFusionPicker(GZ_ENUM_PARAM(FusionPickerState, i16) step);
void DrawFusionSummaryGrid(void);
i16 BuildPairFusionCandidates(i16 skipCalculation);
i16 BuildTripleFusionSummaries(i16 third);
void StoreFusionPairSummary(i16 first, i16 second, const FusionSummary* summary);
FusionSummary* GetFusionPairSummaryCell(i16 first, i16 second);
i16 CreateFusionList(i16 window, i16 count);
void FusionListMenuHandler(MenuBox* menu, i16 index, GZ_ENUM_PARAM(MenuEvent, i16) event);
void FusionSelectionTextHook(i16 plane, i16 event, i16 value);
GZ_ENUM_RETURN(FusionPickerState, i32) CloseFusionPicker(i16 selection);
i16 CreateFusionInfoPlane(i16 unused);
void DrawFusionCharacterDetails(i16 plane, CharacterCore* character);
void DrawFusionStatGroup(i16 plane, i16 x, i16* stats);
i16 CloseFusionPreviewOnClick(i16 plane);
i16 OpenFusionPreviewOnClick(void);
void DrawFusionPreviewCard(i16 plane, CharacterCore* character);
i16 CreateFusionPreviewCard(i16 window, i16 slot);
b16 PreviewFusionCharacter(Character* character);
b16 CloseFusionPreview(void);
void RunPairFusion(void);
void RunTripleFusion(void);
void EndFusion(void);
i16 CommitPairFusion(void);
i16 CommitTripleFusion(void);
Character* LoadFusionResultCharacter(Character* destination);
b16 StageFusionCharacter(i16 id);
i16 StagePairFusionCharacter(i16 first, i16 second, i16 rankChanges);
b32 RestoreFusionCharacter(void);

Character* CreatePairFusionCharacter(i16 first, i16 second, i16 rankChanges);

#endif // GITEN_GAME_FUSIONSCREEN_H
