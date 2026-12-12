#include <rva.h>

#include <Game/Alignment.h>
#include <Input/Mouse.h>
#include <Script/LongVar.h>
#include <Script/Script.h>
#include <Script/ScriptCmd.h>
#include <Script/ScriptOps.h>
#include <Script/ScriptSwitchEncoding.h>
#include <Util/Range.h>

void SwitchOnValue(u8 value, i16 call, i16 exactMatch) {
    i16 entry;
    i16 selected = ReadScriptSwitch(value, &exactMatch, &entry, exactMatch);
    if (selected > SCRIPT_SWITCH_END) {
        if (call) {
            PushCallFrame(g_curScript, 0);
        }
        ScriptJump(exactMatch);
    } else if (selected != SCRIPT_SWITCH_END) {
        if (!call) {
            GotoScript(exactMatch, entry);
        } else {
            CallScript(exactMatch, entry);
        }
    }
}

i16 ReadScriptSwitch(u8 value, i16* target, i16* entry, i16 exactMatch) {
    i16 selected = SCRIPT_SWITCH_END;
    u8 localJump = 0;
    u8 key;
    if (exactMatch) {
        for (key = ReadScriptByte(); key != SCRIPT_SWITCH_END; key = ReadScriptByte()) {
            if (value != key) {
                ReadScriptByte();
                ReadScriptWord();
            } else {
                localJump = ReadScriptByte();
                if (localJump) {
                    *target = ReadJumpTarget();
                } else {
                    ReadScriptBytePair(target, entry);
                }
                selected = key;
            }
        }
        if (localJump) {
            selected |= SCRIPT_SWITCH_LOCAL_JUMP;
        }
        return selected;
    } else {
        for (key = ReadScriptByte(); key != SCRIPT_SWITCH_END; key = ReadScriptByte()) {
            if (value <= key && selected == SCRIPT_SWITCH_END) {
                localJump = ReadScriptByte();
                if (localJump) {
                    *target = ReadJumpTarget();
                } else {
                    ReadScriptBytePair(target, entry);
                }
                selected = key;
            } else {
                ReadScriptByte();
                ReadScriptWord();
            }
        }
    }
    if (localJump) {
        selected |= SCRIPT_SWITCH_LOCAL_JUMP;
    }
    return selected;
}

void OpSwitchOnRandom(i16 call) {
    SwitchOnValue(RandomAverage(1, 100, 0), call, false);
}

void OpSwitchOnSelection(i16 call) {
    SwitchOnValue(g_hoveredObjectId, call, true);
}

void OpSwitchOnAlignmentA(i16 call) {
    i16 alignment = AlignmentClass(GetObjectAlignmentLevelB(ReadObjectRef()));
    alignment = 1 - alignment;
    SwitchOnValue(alignment, call, false);
}

void OpSwitchOnAlignmentB(i16 call) {
    i16 alignment = AlignmentClass(GetObjectAlignmentLevelA(ReadObjectRef()));
    alignment = 1 - alignment;
    SwitchOnValue(alignment, call, false);
}

void OpSwitchOnRange(i16 call) {
    SwitchOnValue(ReadScriptValue(), call, false);
}

void OpSwitchOnActorAttrA(i16 call) {
    SwitchOnValue(g_curScript->actor->core.attitude, call, true);
}

void OpSwitchOnActorAttrB(i16 call) {
    SwitchOnValue(g_curScript->actor->core.fieldState, call, true);
}

void OpSwitchOnValue(i16 call) {
    SwitchOnValue(ReadScriptValue(), call, true);
}
