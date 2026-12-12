#include <rva.h>

#include <Script/EventFlags.h>
#include <Script/LongVar.h>
#include <Script/Script.h>
#include <Script/ScriptOps.h>
#include <Script/ScriptVars.h>
#include <Util/BitChangeMode.h>
#include <Util/BitSet.h>

#include <stddef.h>
#include <stdio.h>

FlagBank g_eventFlags[EVENT_FLAG_BANK_COUNT] = {0};

void SetFlagBank(i16 bank) {
    i16 i;
    for (i = 0; i < EVENT_FLAG_BANK_WORDS; i++) {
        g_eventFlags[bank].words[i] = 0xffffffff;
    }
}

void ClearFlagBank(i16 bank) {
    i16 i;
    for (i = 0; i < EVENT_FLAG_BANK_WORDS; i++) {
        g_eventFlags[bank].words[i] = 0;
    }
}

b32 ChangeEventFlag(u16 bank, u16 index, i16 op) {
    if (bank == EVENT_FLAG_BANK_ACTOR && g_curScript->actor != NULL) {
        return ChangeCharacterFlag(GetFieldActorCore(g_curScript->actor), index, op);
    }
    return ChangeBit(g_eventFlags[bank].bits, index, op);
}

b32 ClearEventFlag(u16 bank, u16 index) {
    return ChangeEventFlag(bank, index, BIT_CHANGE_CLEAR);
}

void ResetEventFlags(void) {
    i16 bank;
    for (bank = 0; bank < EVENT_FLAG_BANK_COUNT; bank++) {
        SetFlagBank(bank);
    }
    ClearFlagBank(EVENT_FLAG_BANK_BOXES);
    ClearFlagBank(EVENT_FLAG_BANK_ACTOR);
    ClearFlagBank(EVENT_FLAG_BANK_SYSTEM);
    ClearEventFlag(EVENT_FLAG_BANK_SCENARIO, 0);
}

b32 TestEventFlag(u16 bank, u16 index) {
    if (bank == EVENT_FLAG_BANK_SCENARIO && index == 0) {
        return false;
    }
    if (bank == EVENT_FLAG_BANK_ACTOR && g_curScript->actor != NULL) {
        return TestCharacterFlag(GetFieldActorCore(g_curScript->actor), index);
    }
    return TestBit(g_eventFlags[bank].bits, index);
}

b32 IsEventFlagSet(u16 bank, u16 index) {
    return TestEventFlag(bank, index);
}

b32 ModifyEventFlag(u16 bank, u16 index, i16 op) {
    return ChangeEventFlag(bank, index, op);
}

b32 SetEventFlag(u16 bank, u16 index) {
    return ChangeEventFlag(bank, index, BIT_CHANGE_SET);
}

b32 ToggleEventFlag(u16 bank, u16 index) {
    return ChangeEventFlag(bank, index, BIT_CHANGE_TOGGLE);
}

u32 GetSystemFlagWord(void) {
    return g_eventFlags[EVENT_FLAG_BANK_SYSTEM].sys.flags;
}

void RestoreSystemVariableFlags(u32 packed) {
    g_eventFlags[EVENT_FLAG_BANK_SYSTEM].sys.flags =
        (g_eventFlags[EVENT_FLAG_BANK_SYSTEM].sys.flags & SYSTEM_VAR_FLAGS_KEEP_MASK)
        | (packed & ~SYSTEM_VAR_FLAGS_KEEP_MASK);
}

void CopySystemConditionBits(u8* bits) {
    i16 i;
    for (i = 0; i < CONDITION_BITMAP_BYTES; i++) {
        g_eventFlags[EVENT_FLAG_BANK_SYSTEM].sys.conditionBits[i] = *bits++;
    }
}

i16 ReadFlagOperand(u16* bank, u16* index) {
    u16 first = ReadScriptByte();
    *index = ReadScriptByte();
    *bank = first & FLAG_BANK_MASK;
    return (first & FLAG_NEGATE) ? FLAG_OPERAND_NEGATED : FLAG_OPERAND_NORMAL;
}

i16 IsEncounterFlagWordAllowed(u16* cond) {
    i16 set;
    if ((*cond & FLAG_BANK_MASK) == FLAG_BANK_MASK
        && (*cond & FLAG_INDEX_MASK) == FLAG_INDEX_MASK) {
        set = true;
    } else {
        set = TestEventFlag(*cond & FLAG_BANK_MASK, *cond >> FLAG_INDEX_SHIFT);
    }
    if ((set == false && !(*cond & FLAG_NEGATE)) || (set != false && (*cond & FLAG_NEGATE))) {
        return true;
    }
    return set;
}

b16 IsFlagWordConditionFalse(u16* cond) {
    i16 set;
    if ((*cond & FLAG_BANK_MASK) == FLAG_BANK_MASK
        && (*cond & FLAG_INDEX_MASK) == FLAG_INDEX_MASK) {
        set = true;
    } else {
        set = TestEventFlag(*cond & FLAG_BANK_MASK, *cond >> FLAG_INDEX_SHIFT);
    }
    if (set == false && !(*cond & FLAG_NEGATE)) {
        return true;
    }
    if (set != false && (*cond & FLAG_NEGATE)) {
        return true;
    }
    return false;
}

b16 IsEventFlagConditionFalse(u16 bank, u16 index) {
    i16 negate = bank & FLAG_NEGATE;
    if (!TestEventFlag(bank & FLAG_BANK_MASK, index)) {
        if (negate) {
            return false;
        }
    } else if (!negate) {
        return false;
    }
    return true;
}

b16 ReadEventFlagConditionFalse(void) {
    u16 bank;
    u16 index;
    if (ReadFlagOperand(&bank, &index)) {
        bank |= FLAG_NEGATE;
    }
    return IsEventFlagConditionFalse(bank, index);
}

void OpModifyEventFlagByValue(void) {
    i32 flag = ReadScriptValue();
    i16 op = ReadScriptValue();
    i8 bank = flag;
    flag >>= FLAG_INDEX_SHIFT;
    ChangeEventFlag(bank & 0xff, flag & 0xff, op);
}

void OpTestEventFlagByValue(void) {
    i32 flag = ReadScriptValue();
    i16 dest = ReadLongVarIndex();
    i8 bank = flag;
    flag >>= FLAG_INDEX_SHIFT;
    SetScriptLongVar(dest, TestEventFlag(bank & 0xff, flag & 0xff));
}

void OpStoreScriptVar(void) {
    i16 index = ReadScriptValue();
    i32 value = ReadScriptValue();
    g_scriptVars[index] = value;
}

void OpLoadScriptVar(void) {
    i16 index = ReadScriptValue();
    i16 dest = ReadLongVarIndex();
    SetScriptLongVar(dest, g_scriptVars[index]);
}

void OpModifyEventFlag(void) {
    CharacterCore* object = ReadScriptObject();
    u16 bank;
    u16 index;
    i16 op;
    ReadFlagOperand(&bank, &index);
    op = ReadScriptValue();
    if (bank != EVENT_FLAG_BANK_ACTOR) {
        ChangeEventFlag(bank, index, op);
    } else if (object != NULL) {
        ChangeCharacterFlag(object, index, op);
    }
}

void OpTestEventFlag(void) {
    CharacterCore* object = ReadScriptObject();
    u16 bank;
    u16 index;
    i16 dest;
    i16 set;
    ReadFlagOperand(&bank, &index);
    dest = ReadLongVarIndex();
    set = false;
    if (bank != EVENT_FLAG_BANK_ACTOR) {
        set = TestEventFlag(bank, index);
    } else if (object != NULL) {
        set = TestCharacterFlag(object, index);
    }
    SetScriptLongVar(dest, set);
}

i16 WriteEventFlags(FILE* fp) {
    return sizeof(g_eventFlags) - fwrite(g_eventFlags, 1, sizeof(g_eventFlags), fp);
}

i16 ReadEventFlags(FILE* fp) {
    return sizeof(g_eventFlags) - fread(g_eventFlags, 1, sizeof(g_eventFlags), fp);
}

i16 WriteScriptVars(FILE* fp) {
    return SCRIPT_VAR_COUNT - fwrite(g_scriptVars, sizeof(g_scriptVars[0]), SCRIPT_VAR_COUNT, fp);
}

i16 ReadScriptVars(FILE* fp) {
    return SCRIPT_VAR_COUNT - fread(g_scriptVars, sizeof(g_scriptVars[0]), SCRIPT_VAR_COUNT, fp);
}
