#ifndef GITEN_SCRIPT_SCRIPTVARS_H
#define GITEN_SCRIPT_SCRIPTVARS_H

#include <rva.h>

#include <EnumDomain.h>
#include <Input/MouseCancelMode.h>
#include <Ints.h>
#include <Script/ScriptBlock.h>
#include <Script/ScriptStatus.h>

typedef struct ScriptFileEntry {
    struct ScriptFileEntry* next;
    ScriptBlock* block;
    i16 holds;
} ScriptFileEntry;

// clang-format off
enum {
    SCRIPT_CACHE_RESIDENT_TAIL_ID = 0xdf
};
// clang-format on

typedef union ScriptScratchValue {
    u32 value;
    u16 word;
    u8 byte;
} ScriptScratchValue;

#define SCRIPT_LONG_VAR_COUNT 26
#define SCRIPT_LONG_VAR_NONE (-1)
#define SCRIPT_SYSTEM_VAR_FIRST 18
#define SCRIPT_SYSTEM_VAR_COUNT 8

void ClearScriptLongVars(void);

extern ScriptFileEntry* g_scriptFiles;

ScriptFileEntry* ScriptFileListTail(ScriptFileEntry* entry);
ScriptBlock* AppendScriptFileToCache(i16 file);
void PreloadScriptFiles(void);
ScriptEntry FindCachedScriptEntry(i16 file, i16 entry);
void LoadScriptFileAsCachedId(i16 cacheId, i16 sourceFile);
void HoldScriptFiles(void);
void ThawObjectsForScript(void);
i16 FindFavouredMember(void);
void ReleaseScriptFiles(void);
void TrimScriptFileCache(void);
void OpShowBackground(void);
void OpRestoreBackground(void);

u32 GetScriptLongVar(i16 index);
u32 SetScriptLongVar(i16 index, u32 value);
void SwapScriptLongVars(i16 a, i16 b);
void CopyScriptLongVar(i16 dst, i16 src);
void ClearScriptLongVar(i16 index);
void ClearScriptLongVars(void);
void SaveSystemVars(u32* vars, u32* systemFlagWord);
void RestoreSystemVars(u32* vars, u32* systemFlagWord);
void ClearSystemVars(void);
i32 FreeCallFrame(i32 frame);
i16 AccessScriptReg(i16 write, i16 index, i16 value);
i32 NewCallFrame(void);
i32 FreeCallFrames(i32 stack);
void TransferFrameVars(i32 frame, i16 load);

extern b16 g_inChoices;

#define SCRIPT_VAR_COUNT 256
extern i32 g_scriptVars[SCRIPT_VAR_COUNT];

void SetWindowOption(i16 option);
b16 SetHold(b16 on);

b16 OpBeginChoices(i16 window);

b16 OpNextChoice(i16 window);

b16 FinishScriptChoice(i16 window);

b16 OpEndChoices(i16 window);

b16 OpRunChoiceMenu(i16 window);

void OpGetSelectedObjectId(void);

void OpGetHoveredObjectId(void);

void OpScrollWindow(i16 window);

void OpGetWindowScrollTop(i16 window);

void OpSetWindowScrollTop(i16 window);

void OpGetWindowIndent(i16 window);

void OpSetWindowIndent(i16 window);

void OpGetWindowScrollStep(i16 window);

void OpSetWindowScrollStep(i16 window);

void OpGetWindowCursor(i16 window);

void OpSetWindowCursor(i16 window);

void ClearMessageWindow(i16 window);

void StartDebugScene(i16 scene, i16 arg, i16 phase);

void OpSetMessageHook(void);
void RunMessageHook(void);

typedef enum ScriptSceneStep {
    SCRIPT_SCENE_STEP_START = 0,
    SCRIPT_SCENE_STEP_ADVANCE_TEXT = 1,
    SCRIPT_SCENE_STEP_RUN = 2,
    SCRIPT_SCENE_STEP_END = 3,
    SCRIPT_SCENE_STEP_RESUME_FIELD_MAP = 4,
    SCRIPT_SCENE_STEP_WAIT_PERIOD = 5
} ScriptSceneStep;

void WaitForScriptText(i16 window);
void AdvanceScriptTextWindow(i16 window);
b16 RunActorScene(void);
b16 RunScriptScene(void);
b16 StepOnTextPeriod(i16 window);

void OpPrintRosterName(void);

void OpPrintOperandText(void);

extern char g_formattedNumber[64];

void OpPrintNumber(void);

void OpStartTickCounter(void);

void OpPauseTickCounter(void);

void OpStopTickCounter(void);

void OpGetTickCounter(void);

void OpSetTickCounter(void);

void OpStartCountdown(void);

void DrawDownCountdown(u16 amount);
b16 FireCountdownEvent(void);

void OpPeekPokeScratch(void);

i16 OpWaitMessage(i16 window);

i16 AccessScriptReg(i16 write, i16 index, i16 value);

void TickCounter(void);

#endif
