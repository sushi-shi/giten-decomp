#include <rva.h>

#include <Game/BattleEffect.h>
#include <Game/Condition.h>
#include <Game/Field.h>
#include <Game/FieldObject.h>
#include <Game/FieldScreen.h>
#include <Game/FieldSight.h>
#include <Game/StateStack.h>
#include <Script/LongVar.h>
#include <Script/Script.h>
#include <Script/ScriptOps.h>
#include <Script/ScriptState.h>
#include <Script/ScriptVars.h>

void OpEnterFieldMap(void) {
    i16 query = ReadScriptByte();
    if (query) {
        i16 index = ReadLongVarIndex();
        SetScriptLongVar(index, GetFieldEntryState());
    } else {
        i16 map = ReadScriptValue();
        i16 hold = 1 - ReadScriptValue();
        i16 countA = ReadScriptValue();
        i16 rateA = ReadScriptValue();
        i16 countB = ReadScriptValue();
        i16 rateB = ReadScriptValue();
        SetGameStep(SCRIPT_SCENE_STEP_RESUME_FIELD_MAP);
        SetGameSub(ExchangeViewHold(hold));
        ThawObjectsForScript();
        EnterFieldMap(map, countA, rateA, countB, rateB, FIELD_MAP_SCRIPT_EVENT);
        HoldScriptFiles();
        SaveScriptState();
    }
}

void OpIfEventObjectIs(void) {
    const i16 target = ReadBranchTarget();
    const i16 different = ReadScriptValue();
    b32 matches = false;
    if (g_actorId == g_targetId && !different) {
        matches = true;
    } else if (g_actorId != g_targetId && different) {
        matches = true;
    }
    ScriptJumpUnless(target, matches);
}

void OpIfBattleResult(void) {
    const i16 target = ReadBranchTarget();
    const i16 multiple = ReadScriptValue();
    b32 matches = false;
    if ((g_targetCount == 1 && multiple == false) || (g_targetCount >= 2 && multiple == true)) {
        matches = true;
    }
    ScriptJumpUnless(target, matches);
}

i16 OpCountObjectsAt(void) {
    i16 index = ReadLongVarIndex();
    i16 ref = ReadObjectRef();
    i16 mode = ReadScriptValue();
    MapCoord point = ResolveScriptObjectCoord(ref);
    i16 count = CountObjectsAt(point.x, point.y, mode + 1, ResolveScriptObject(ref)->id);
    SetScriptLongVar(index, count);
    return count;
}

void OpIfStatusPositive(const i16 invert) {
    const i16 target = ReadBranchTarget();
    b32 matches = false;
    if (g_statusCondition > 0 && !invert) {
        matches = true;
    } else if (g_statusCondition == INFLICT_NONE && invert) {
        matches = true;
    }
    ScriptJumpUnless(target, matches);
}

void OpIfInBattle(void) {
    const i16 target = ReadBranchTarget();
    const i16 invert = ReadScriptValue();
    b32 matches = false;
    if (g_fieldBattleActive && !invert) {
        matches = true;
    } else if (!g_fieldBattleActive && invert) {
        matches = true;
    }
    ScriptJumpUnless(target, matches);
}

void OpGetBattleOutcome(void) {
    i16 index = ReadLongVarIndex();
    SetScriptLongVar(index, g_battleOutcome);
}

void OpSetFieldOption(void) {
    ExchangeFieldOption(ReadScriptValue());
}

void OpSetFieldParams(void) {
    i16 first = ReadScriptValue();
    i16 second = ReadScriptValue();
    SetFieldParams(first, second, ReadScriptValue());
}
