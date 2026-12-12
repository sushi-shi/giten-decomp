#ifndef GITEN_SCRIPT_SCRIPTOPS_H
#define GITEN_SCRIPT_SCRIPTOPS_H

#include <rva.h>

#include <EnumDomain.h>
#include <Enums.h>
#include <Game/FusionMenuStep.h>
#include <Game/MoveCommand.h>
#include <Script/ActorAlertMode.h>
#include <Script/ActorSpoilKind.h>
#include <Script/BranchMode.h>
#include <Script/ScriptPanel.h>
#include <Script/ScriptStatus.h>
#include <Script/WindowReverseMode.h>
#include <Text/TextColorPart.h>
#include <Util/Compare.h>

typedef enum ScriptFlagAction {
    SCRIPT_FLAG_TEST = 0,
    SCRIPT_FLAG_SET = 1,
    SCRIPT_FLAG_CLEAR = 2,
    SCRIPT_FLAG_TOGGLE = 3,
} ScriptFlagAction;

void SetWindowReverse(i16 window, i16 mode);

void OpSetWindowColor(i16 window, i16 part);

void StashWindowColor(i16 window, i32 save);

void BeginWindowAltText(i16 window);

void EndWindowAltText(i16 window);

void BeginWindowInstantText(i16 window);

void EndWindowInstantText(i16 window);

void OpSetWindowAltColor(i16 window);
void ResetWindowAltColor(i16 window);

void OpSetWindowInstantColor(i16 window);
void ResetWindowInstantColor(i16 window);

void OpCreateScriptMenu(void);

void OpRunScriptMenu(void);

void OpDestroyScriptMenu(void);

void OpAddMenuLine(void);

void OpGetMenuTag(void);

void OpSetMenuLineColor(void);

void OpClearMenuHighlight(void);

void OpGetMenuCursor(void);

void OpRedrawScriptMenu(void);

void OpSetMenuScroll(void);

void OpAllocLongArray(void);

void OpFreeLongArray(void);

void OpGetLongArrayItem(void);

void OpSetLongArrayItem(void);

void OpLoadDataFile(void);

void OpFreeDataFile(void);

void OpReadRecordInt(void);

void OpReadDataInt(void);

void OpSaveSceneCell(void);

void OpCaptureDataString(void);

void OpCaptureRecordString(void);

void OpCallTextScript(void);

typedef enum ScriptItemListOperation {
    SCRIPT_ITEM_LIST_BUY = 0,
    SCRIPT_ITEM_LIST_SELL = 1
} ScriptItemListOperation;

typedef enum ScriptBagCategory {
    SCRIPT_BAG_CATEGORY_ALL = 0,
    SCRIPT_BAG_CATEGORY_NON_SCENARIO = 20,
    SCRIPT_BAG_CATEGORY_PRICED_NON_SCENARIO = 21,
    SCRIPT_BAG_CATEGORY_ZERO_PRICE = 22
} ScriptBagCategory;

b16 OpStepListMenu(void);
void OpSetMenuCharacter(void);

typedef enum SaveDataOperation {
    SAVE_DATA_SUMMARY = 0,
    SAVE_DATA_SAVE = 1,
    SAVE_DATA_LOAD = 2,
    SAVE_DATA_SUMMARY_TEXT = 3
} SaveDataOperation;

b16 OpSaveDataCommand(void);

void OpIfFlags(b16 all);

void OpEnterFieldMap(void);

void OpIfEventObjectIs(void);

void OpIfBattleResult(void);

i16 OpCountObjectsAt(void);

void OpIfStatusPositive(i16 invert);

void OpIfInBattle(void);

void OpGetBattleOutcome(void);

void OpSetFieldOption(void);

void OpSetFieldParams(void);

void SwitchOnValue(u8 value, i16 call, i16 exactMatch);

i16 ReadScriptSwitch(u8 value, i16* target, i16* entry, i16 exactMatch);

void OpSwitchOnRandom(i16 call);

void OpSwitchOnSelection(i16 call);

void OpSwitchOnAlignmentA(i16 call);

void OpSwitchOnAlignmentB(i16 call);

void OpSwitchOnRange(i16 call);

void OpSwitchOnActorAttrA(i16 call);

void OpSwitchOnActorAttrB(i16 call);

void OpSwitchOnValue(i16 call);

void DespawnScriptActor(void);

void RetireScriptActor(void);

i16 StepScriptActor(i16 turn);

void OpStoreActorDistance(void);

void PlaceScriptActor(void);

typedef enum ActorRewardKind {
    ACTOR_REWARD_FIRST_ITEM = 0,
    ACTOR_REWARD_SECOND_ITEM = 1,
    ACTOR_REWARD_GEM = 2,
    ACTOR_REWARD_PICK_ITEM = 3,
    ACTOR_REWARD_SPOIL_MACCA = 4,
    ACTOR_REWARD_SPOIL_MAGNETITE = 5,
    ACTOR_REWARD_SPOIL_EXPERIENCE = 6,
    ACTOR_REWARD_RANDOM = 7,
    ACTOR_REWARD_HEALED = 7,
    ACTOR_REWARD_RANDOM_B = 8,
    ACTOR_REWARD_BOMB_ATTACK = 8,
    ACTOR_REWARD_PUNCH_ATTACK = 9
} ActorRewardKind;

void GrantActorReward(i16 kind);

struct CharacterCore;
i16 PickEquipmentReward(struct CharacterCore* character);

void GrantActorSpoil(i16 kind);

void OpSetObjectPresence(void);

void DismissTalkTarget(void);

void OpJumpUnlessActorCanStep(i16 invert, i16 turn);

i16 OpSetActorAlert(i16 level);

void OpJumpUnlessPlayerInLine(i16 invert);

b16 OpPushReturnTarget(void);

b16 DropCallFrame(void);

b16 SwapCallFrames(void);

b16 ClearCallStack(void);

i16 ReturnFromCall(void);

void RestartScript(i16 file, i16 entry);

void OpLoadScriptFileAsCachedId(void);

void RequestQuit(void);

void OpChangeHp(i16 sign);

void OpChangeMp(i16 sign);

void OpBoostPool(void);

i16 ReadBranchTarget(void);

void OpJumpUnlessCompare(ComparisonOperator op, i32 withRhs);

b32 OpApplyAndCompareEventFlag(ScriptFlagAction action, b32 expectedSet);

void OpJumpUnlessFlagResultEquals(ScriptFlagAction action, b32 expectedSet);

void OpJumpIfFlagConditionTrue(void);

typedef enum StatContestLevel {
    STAT_CONTEST_LEVEL_0 = 0,
    STAT_CONTEST_LEVEL_1 = 1,
    STAT_CONTEST_LEVEL_2 = 2,
    STAT_CONTEST_LEVEL_3 = 3
} StatContestLevel;

void OpJumpUnlessStatContest(i16 level, i16 invert, b16 swap);

void OpJumpUnlessPlayerInView(i16 invert);

void OpJumpUnlessHpPercentRoll(ComparisonOperator op);

void OpJumpUnlessHpQuarterRoll(ComparisonOperator op);

void OpJumpUnlessPlayerNearFront(i16 invert);

void OpJumpUnlessPlayerAtRange(i16 invert);

void OpJumpUnlessActorVisible(i16 invert);

void OpJumpUnlessInRoster(i16 invert);

void OpJumpUnlessRosterFull(i16 invert);

void OpJumpUnlessAlignmentMatch(i16 invert);

void OpJumpUnlessCanAfford(i16 invert);

void OpJumpUnlessInParty(i16 invert);

void OpJumpUnlessRosterHasNoDemons(i16 invert);

void OpJumpUnlessHealthy(i16 invert);

void OpJumpUnlessCompanionHealthy(i16 invert);

void OpJumpUnlessHeroEquipped(i16 invert);

void OpIfNoActor(i16 negate);

void OpIfFacing(i16 negate);

void OpIfReturnFacing(i16 negate);

void OpIfObjectHasCondition(i16 negate);

void OpIfHasItem(i16 negate);

void OpIfHasAllItems(i16 negate);

void OpGiveItem(void);

void OpTakeItem(void);

void OpOpenItemListWindow(void);

void OpCloseItemListWindow(void);

void OpRedrawItemListTotal(void);

void OpIfPoolHasItems(i16 negate);

void OpIfBagHasEntries(i16 negate);

void OpGetItemPrice(void);

void OpStashBagAndGemItems(void);

void OpAdjustItemCount(void);

void OpListBagByCategory(void);

void OpGetBagEntry(void);

void OpClearBagEntry(void);

void OpTakeDropSlot(void);

i16 OpCallSubScene(void);

void OpCopyItemRecord(void);

void OpOpenFusionScreen(i16 kind);

void OpRunFusion(b16 triple);

void OpEndFusion(void);

void OpJumpIf(b16 cond);

void OpSkipJumpTarget(i16 unused);

void OpIfDemonCount(i16 mode, i16 limit);

void OpGetFusionResult(void);

void OpAddMagnetite(i16 sign);

void OpAddMacca(i16 sign);

void OpQueueAutoMoves(void);

void OpChangeMap(void);

void OpSetWorldMapSpot(void);

void OpAddRoutePoint(void);

void OpGetPlayerLocation(void);

void OpSetPlayerPosition(void);

void OpIfBlockedToward(i16 negate, i16 turn);

i16 PlayScreenTransition(i16 effect);

i16 OpScreenTransition(void);

void AddScriptCharacterToRoster(struct Character* character, i16 unused);

i16 OpAddToRoster(void);

i16 OpRemoveFromRoster(void);

i16 OpJoinActiveParty(void);

i16 OpLeaveActiveParty(void);

b16 OpSelectPartySlot(void);

b16 OpEndPartySlotSelect(void);

i16 OpCountActiveParty(void);

i16 OpGetCombatantId(void);

void OpIfObjectIsAlly(i16 negate);

void OpRebalanceMemberStats(void);

void OpAddMemberSkill(void);

void OpSwitchOnMoonPhase(i16 call);

void OpGetActorMoonValue(void);

void OpAdvanceClock(void);

void OpGetTicksUntilMoonPhase(void);

void OpGetDayCount(void);

void OpGetTimeOfDay(void);

void OpRollActorMagnetite(void);

void OpRollActorMacca(void);

i32 ReadScriptValue(void);

void OpSetObjectField(void);

void OpFindMemberByPoolState(i16 all, i16 pools);

void OpFindMemberWithCondition(i16 all);

void OpFindMemberByAlignmentA(i16 all);

void OpFindMemberByAlignmentB(i16 all);

void OpCountItemOwned(void);

b16 OpPlaceSprite(i16 variant);

b16 OpHideSprite(void);

void OpFadeIn(void);

void OpFadeOut(void);

void OpRefreshFieldScreen(void);

void OpFadeOutAndClear(void);

void OpResetMask(void);

void OpDrawImage(void);

void OpFillScreenCells(void);

void OpMaskScreenCells(void);

void OpEnableBackground(void);

void OpSkipValueAndVar(void);

void OpPollMouseClick(void);

void OpPlayAnimation(void);

void OpSwapScreenState(void);

void OpPushGameState(void);

void OpShowPicture(void);

void OpShowEventPicture(void);

void OpSaveRestoreScreen(void);

#endif
