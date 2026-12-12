#ifndef GITEN_SCRIPT_SCRIPT_H
#define GITEN_SCRIPT_SCRIPT_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/CharacterCore.h>
#include <Game/FieldActor.h>
#include <Game/GameState.h>
#include <Ints.h>
#include <Script/ObjectRef.h>
#include <Script/ScriptBlock.h>
#include <Script/ScriptStatus.h>
#include <Script/ScriptVars.h>

typedef struct ScriptContext {
    i16 mode;
    FieldActor* actor;
    i32 callStack;
    u32 codeBase;
    u16 pc;
} ScriptContext;

static __inline void ClearScriptPosition(ScriptContext* script) {
    script->codeBase = 0;
    script->pc = 0;
}

typedef struct ScriptFrame {
    i32 next;
    i32 prev;
    u32 codeBase;
    i16 pc;
    u32 sysVars[SCRIPT_SYSTEM_VAR_COUNT];
    u32 systemFlagWord;
    i16 argA;
    i16 argB;
} ScriptFrame;

extern ScriptContext* g_curScript;

extern i16 g_scriptRegs[16];

extern i16 g_scriptArgA;
extern i16 g_scriptArgB;

FieldActor* GetScriptActor(void);
i16 GetScriptActorId(void);
i16 ObjectSlotOfId(i16 id);

static __inline i16 ScriptObjectRefFromSlot(i16 slot) {
    return SCRIPT_REF_SLOT_BASE - slot;
}

ScriptContext* SetCurrentScript(ScriptContext* script);
ScriptContext* GetCurrentScript(void);
#define ScriptBooleanMatches(value, negate) (((value) && !(negate)) || (!(value) && (negate)))

void ScriptJump(i16 pc);
b32 ScriptJumpUnless(i16 pc, b32 condition);
b16 ScriptJumpTo(u32 codeBase, i16 pc);
i32 PushCallFrame(ScriptContext* script, i16 keepVars);
i32 TopCallFrame(ScriptContext* script);
void PopCallFrame(ScriptContext* script, i16 discard);
void UnwindCallFrames(ScriptContext* script);
void SwapTopCallFrames(ScriptContext* script);
b16 ScriptJumpWithArgs(u32 codeBase, i16 pc, i16 argA, i16 argB);

void StartScript(i16 file, i16 entry, ScriptContext* script);
void StartScriptInCode(u32 code, i16 arg, i16 entry, ScriptContext* script);
void EndScript(ScriptContext* script);
ScriptContext* AllocScriptContext(i16 mode, FieldActor* actor);
ScriptContext* FreeScriptContext(ScriptContext* script);
u16 NextScriptChar(i16 window);
#ifdef GITEN_COMPAT
enum {
    SCRIPT_TEXT_SINGLE_BYTE_MAX = 0xff,
    SCRIPT_TEXT_TRAIL_BYTE_MASK = 0xff,
    SCRIPT_TEXT_TRAIL_BYTE_MIN = 0x40,
    SCRIPT_TEXT_TRAIL_BYTE_MAX = 0xfc,
    SCRIPT_TEXT_TRAIL_BYTE_EXCLUDED = 0x7f
};
#endif

i16 StepScript(i16 window, u16 ch);
#define StepNextScriptChar(window) StepScript((window), NextScriptChar((window)))
i16 RunScript(i16 file, i16 entry, i16 window);
void RunCurrentScript(void);
i16 RunScriptStep(i16 window);
i16 TickScript(i16 window);
u16 RetakeDeferredChar(i16 window, i16 result, const char* caller);

ScriptEntry ResolveScriptEntry(i16 file, i16 entry);
void GotoScript(i16 file, i16 entry);
void CallScript(i16 file, i16 entry);
void OpJumpScript(i16 call);
i16 ReadJumpTarget(void);
void OpJump(void);

i16 SetActorMode(i16 mode);

CharacterCore* ResolveScriptObject(i16 id);
MapCoord ResolveScriptObjectCoord(i16 id);

void OpConvertCharacterRef(void);

typedef enum CharacterRefConversion {
    ROSTER_TO_PARTY = 0,
    PARTY_TO_ROSTER = 1,
    ROSTER_TO_OBJECT_REF = 2,
    OBJECT_REF_TO_ROSTER = 3,
    PARTY_TO_OBJECT_REF = 4,
    OBJECT_REF_TO_PARTY = 5,
    ROSTER_TO_CHARACTER_ID = 6,
    CHARACTER_ID_TO_ROSTER = 7
} CharacterRefConversion;

i16 ResolveObjectRosterSlot(i16 ref);

u8 ReadScriptByte(void);
u16 ReadScriptWord(void);
u32 ReadScriptLong(void);
u16 ReadScriptChar(void);
i32 ReadObjectRef(void);
CharacterCore* ReadScriptObject(void);

i16 ReadObjectId(void);

i16 ResolveObjectId(i16 ref);

i32 GetObjectMacca(i16 ref);

i32 GetObjectMagnetite(i16 ref);

#endif
