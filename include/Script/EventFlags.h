#ifndef GITEN_SCRIPT_EVENTFLAGS_H
#define GITEN_SCRIPT_EVENTFLAGS_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/ConditionId.h>
#include <Ints.h>
#include <Util/BitChangeMode.h>

#include <stdio.h>

#define EVENT_FLAG_BANK_COUNT 16
#define EVENT_FLAG_BANK_WORDS 8
#define EVENT_FLAG_BANK_BYTES 32

typedef union FlagBank {
    u8 bits[EVENT_FLAG_BANK_BYTES];
    u32 words[EVENT_FLAG_BANK_WORDS];
    struct {
        u32 flags;
        u8 conditionBits[CONDITION_BITMAP_BYTES];
    } sys;
} FlagBank;

typedef enum EventFlagBank {
    EVENT_FLAG_BANK_SCENARIO = 0,
    EVENT_FLAG_BANK_SCENARIO_2 = 1,
    EVENT_FLAG_BANK_OWNED = 2,
    EVENT_FLAG_BANK_BOXES = 4,
    EVENT_FLAG_BANK_ITEM_EFFECTS = 7,
    EVENT_FLAG_BANK_LEVEL = 8,
    EVENT_FLAG_BANK_AREA = 9,
    EVENT_FLAG_BANK_SCRATCH = 12,
    EVENT_FLAG_BANK_LEVEL_SCRATCH = 13,
    EVENT_FLAG_BANK_ACTOR = 14,
    EVENT_FLAG_BANK_SYSTEM = 15
} EventFlagBank;

#define LEVEL_FLAG_NO_ENEMIES 0
enum {
    AREA_FIXED_BACKGROUND = 0x7b
};
extern FlagBank g_eventFlags[EVENT_FLAG_BANK_COUNT];

typedef enum ItemEffectFlag {
    ITEM_EFFECT_CORE_SHIELD = 0xfd,
    ITEM_EFFECT_SOMA_CUP_USED = 0xfe,
    ITEM_EFFECT_KUSHINADA_JAR_USED = 0xff
} ItemEffectFlag;

#define FLAG_BANK_MASK 0x7f
#define FLAG_NEGATE 0x80
#define FLAG_INDEX_MASK 0xff00
#define FLAG_INDEX_SHIFT 8

#define SYSTEM_VAR_FLAGS_KEEP_MASK 0x3fc0ffff

typedef enum FlagOperandNegation {
    FLAG_OPERAND_NEGATED = -1,
    FLAG_OPERAND_NORMAL = 0
} FlagOperandNegation;

i16 IsEncounterFlagWordAllowed(u16* condition);
b16 IsFlagWordConditionFalse(u16* condition);

void SetFlagBank(i16 bank);
void ClearFlagBank(i16 bank);
b32 ChangeEventFlag(u16 bank, u16 index, i16 op);
b32 ClearEventFlag(u16 bank, u16 index);
b32 SetEventFlag(u16 bank, u16 index);
b32 ToggleEventFlag(u16 bank, u16 index);
b32 IsEventFlagSet(u16 bank, u16 index);
b32 ModifyEventFlag(u16 bank, u16 index, i16 op);
b32 TestEventFlag(u16 bank, u16 index);
u32 GetSystemFlagWord(void);
void RestoreSystemVariableFlags(u32 packed);
void CopySystemConditionBits(u8* bits);

void OpModifyEventFlagByValue(void);

void OpTestEventFlagByValue(void);

void OpStoreScriptVar(void);

void OpLoadScriptVar(void);

void OpModifyEventFlag(void);

void OpTestEventFlag(void);

i16 ReadEventFlags(FILE* fp);
i16 WriteEventFlags(FILE* fp);
i16 ReadScriptVars(FILE* fp);
i16 WriteScriptVars(FILE* fp);

b16 IsEventFlagConditionFalse(u16 bank, u16 index);
b16 ReadEventFlagConditionFalse(void);
i16 ReadFlagOperand(u16* bank, u16* index);

void ResetEventFlags(void);

#endif
