#ifndef GITEN_SCRIPT_SCRIPTCMD_H
#define GITEN_SCRIPT_SCRIPTCMD_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/AlignmentSide.h>
#include <Game/CharacterPools.h>
#include <Game/CharacterStat.h>
#include <Input/MouseCancelMode.h>
#include <Ints.h>

typedef enum ItemCountScope {
    ITEM_COUNT_BAG = 0,
    ITEM_COUNT_EQUIPMENT = 1,
    ITEM_COUNT_BAG_AND_EQUIPMENT = 2
} ItemCountScope;

struct ItemSlot;
i16 CountItemInSlots(i16 item, struct ItemSlot* slots);

typedef struct ScriptChoice {
    struct ScriptChoice* next;
    i16 x;
    i16 y;
    i16 width;
    i16 value;
    u16 disabled : 1;
    u16 : 15;
} ScriptChoice;

ScriptChoice* ListTail(ScriptChoice* node);
ScriptChoice* AppendScriptChoice(ScriptChoice** head);
ScriptChoice* FreeScriptChoices(ScriptChoice* head);
ScriptChoice*
PrintScriptChoice(i16 window, ScriptChoice** head, const char* text, i16 value, i16 disabled);
ScriptChoice* PushScriptChoiceMenu(ScriptChoice* choices, i16 window, i16 keep, i16 cancelMode);
void InitScriptChoiceMenu(ScriptChoice* choices, i16 window, i16 keep, i16 cancelMode);
i16 FindScriptChoiceAtMouse(void);
i16 PollScriptChoiceMenu(void);
typedef enum ScriptChoiceSubstep {
    SCRIPT_CHOICE_SUBSTEP_INITIALIZE = 0,
    SCRIPT_CHOICE_SUBSTEP_POLL = 1
} ScriptChoiceSubstep;

b16 RunScriptChoiceState(void);

void OpIfMemberHasCondition(void);
void OpSaveObjectConditions(void);
void OpApplyObjectCondition(void);
void OpClearObjectCondition(void);
i32 GetObjectStatTotal(i16 ref, i16 stat);
i32 GetObjectLevel(i16 ref);
i32 GetObjectAlignmentLevelB(i16 ref);
i32 GetObjectAlignmentLevelA(i16 ref);
typedef enum AlignmentStepMode {
    ALIGNMENT_STEP_TO_POSITIVE = 0,
    ALIGNMENT_STEP_TO_NEUTRAL = 1,
    ALIGNMENT_STEP_TO_NEGATIVE = 2
} AlignmentStepMode;

i16 StepForMode(i16 mode);
void OpShiftPlayerAlignmentB(void);
void OpShiftPlayerAlignmentA(void);
b16 OpLevelUpMember(void);
void OpAddFamiliarityCount(i16 negate);
void OpAddActorFamiliarity(i16 negate);
void OpAddActorLevelGap(i16 negate);
void OpSetActorFamiliarity(void);
void OpSetActorLevelGap(void);
void OpSetActorAttitude(void);
void OpSetActorFieldState(void);
void OpSetObjectFamiliarity(i16 negate);
void OpBranchOnItemsFit(i16 invert);
void OpRemovePendingItem(void);
void OpAddPendingItem(void);
void OpMaskRosterByKind(void);
void OpRecoverRosterPool(i16 pool);
void OpCureRosterCondition(void);

#endif
