#include <rva.h>

#include <Game/FieldObject.h>
#include <Game/FieldSight.h>
#include <Game/FusionScreen.h>
#include <Game/GameState.h>
#include <Game/Party.h>
#include <Game/PartyCommand.h>
#include <Game/SkillUse.h>
#include <Mem/Alloc.h>
#include <Mem/Handle.h>
#include <Script/LongVar.h>
#include <Script/ObjectRef.h>
#include <Script/Script.h>
#include <Script/ScriptOperand.h>
#include <Script/ScriptOps.h>
#include <Script/ScriptText.h>
#include <Script/ScriptVars.h>
#include <Script/ScriptVm.h>
#include <Script/TextState.h>
#include <Text/TextPlane.h>
#include <Text/TextWindow.h>

#include <mbctype.h>
#include <mbstring.h>
#include <stddef.h>
#include <string.h>

char g_numberUnit[64];

ScriptContext* g_curScript;

i16 ObjectSlotOfId(i16 id) {
    id = SCRIPT_REF_SLOT_BASE - id;
    return id;
}

i16 GetScriptActorId(void) {
    FieldActor* actor = GetScriptActor();
    if (actor == NULL) {
        return CHARACTER_ID_NONE;
    }
    return actor->core.id;
}

i16 ResolveObjectId(i16 ref) {
    i16 slot = ObjectSlotOfId(ref);
    if (slot == 16) {
        return GetPartyRosterId(FindFavouredMember());
    }
    if (slot == 17) {
        return GetScriptActorId();
    }
    if (slot == 18) {
        return GetRosterId(RosterSlotOfId(GetScriptActorId()));
    }
    if (slot == 19) {
        return GetScriptActorId();
    }
    if (slot == 20) {
        return GetCombatant(g_actorId)->id;
    }
    if (slot == 21) {
        return GetCombatant(g_targetId)->id;
    }
    if (slot == 22 || slot == 23) {
        return LoadFusionResultCharacter(GetCharacter(CHARACTER_SLOT_FUSION_RESULT))->core.id;
    }
    return GetCharacterId(slot);
}

i16 ResolveObjectRosterSlot(i16 ref) {
    return RosterSlotOfId(ResolveObjectId(ref));
}

void OpConvertCharacterRef(void) {
    i16 index = ReadLongVarIndex();
    i16 kind = ReadScriptValue();
    i16 value = GetScriptLongVar(index);
    i16 slot;
    switch (kind) {
        case ROSTER_TO_PARTY:
            value = FindPartySlot(value);
            break;
        case PARTY_TO_ROSTER:
            value = GetPartySlot(value);
            break;
        case ROSTER_TO_OBJECT_REF:
            slot = FindCharacter(GetRosterId(value));
            value = slot >= 0 ? ScriptObjectRefFromSlot(slot) : -15;
            break;
        case OBJECT_REF_TO_ROSTER:
            value = ResolveObjectRosterSlot(value);
            break;
        case PARTY_TO_OBJECT_REF:
            slot = FindCharacter(GetPartyRosterId(value));
            value = slot >= 0 ? ScriptObjectRefFromSlot(slot) : -15;
            break;
        case OBJECT_REF_TO_PARTY:
            value = FindPartyPositionOfId(ResolveObjectId(value));
            break;
        case ROSTER_TO_CHARACTER_ID:
            value = GetRosterId(value);
            break;
        case CHARACTER_ID_TO_ROSTER:
            value = FindRosterSlotById(value);
            break;
    }
    SetScriptLongVar(index, value);
}

FieldActor* GetScriptActor(void) {
    return g_curScript->actor;
}

CharacterCore* ResolveScriptObject(i16 id) {
    if (id == SCRIPT_REF_FAVOURED_MEMBER) {
        return GetPartyCharacter(FindFavouredMember());
    }
    if (id == SCRIPT_REF_ACTOR) {
        return GetFieldActorCore(GetScriptActor());
    }
    if (id == SCRIPT_REF_ACTOR_BY_ID) {
        return GetCharacterCore(GetCharacterById(GetScriptActorId()));
    }
    if (id == SCRIPT_REF_ACTOR_ALIAS) {
        return GetFieldActorCore(GetScriptActor());
    }
    if (id == SCRIPT_REF_BATTLE_ACTOR) {
        return GetCombatant(g_actorId);
    }
    if (id == SCRIPT_REF_BATTLE_TARGET) {
        return GetCombatant(g_targetId);
    }
    if (id == SCRIPT_REF_FUSION_RESULT || id == SCRIPT_REF_FUSION_RESULT_ALIAS) {
        return GetCharacterCore(
            LoadFusionResultCharacter(GetCharacter(CHARACTER_SLOT_FUSION_RESULT))
        );
    }
    if (id < 0) {
        return AsCharacter(GetCharacter(ObjectSlotOfId(id)));
    }
    if (id >= SCRIPT_REF_CHARACTER_BASE) {
        Character* character = GetCharacter(14);
        LoadCharacterCore(id - SCRIPT_REF_CHARACTER_BASE, character);
        return GetCharacterCore(character);
    }
    if (id >= SCRIPT_REF_ROSTER_BASE) {
        return GetRosterCharacter(id - SCRIPT_REF_ROSTER_BASE);
    }
    if (id >= SCRIPT_REF_PARTY_BASE) {
        return GetPartyCharacter(id - SCRIPT_REF_PARTY_BASE);
    }
    return GetFieldActorCore(GetFieldActor(id));
}

MapCoord ResolveScriptObjectCoord(i16 id) {
    MapCoord point;
    point.x = 0;
    point.y = 0;
    if (id >= SCRIPT_REF_PARTY_BASE || id == SCRIPT_REF_ACTOR_BY_ID
        || (id < 0 && id >= SCRIPT_REF_FAVOURED_MEMBER) || id == SCRIPT_REF_FUSION_RESULT
        || id == SCRIPT_REF_FUSION_RESULT_ALIAS) {
        return GetMapCoord();
    }
    if (id == SCRIPT_REF_ACTOR || id == SCRIPT_REF_ACTOR_ALIAS) {
        FieldActor* actor = g_curScript->actor;
        if (actor != NULL) {
            point.x = actor->pos.x;
            point.y = actor->pos.y;
        }
    } else if (id == SCRIPT_REF_BATTLE_ACTOR) {
        return GetCombatantCoord(g_actorId);
    } else if (id == SCRIPT_REF_BATTLE_TARGET) {
        return GetCombatantCoord(g_targetId);
    }
    return point;
}

i32 ReadObjectRef(void) {
    i16 kind = ReadScriptByte();
    i32 value = ReadScriptValue();
    switch (kind) {
        case OBJECT_REF_DIRECT:
            break;
        case OBJECT_REF_CHARACTER_ID:
            return value + SCRIPT_REF_CHARACTER_BASE;
        case OBJECT_REF_PARTY_SLOT:
            return value + SCRIPT_REF_PARTY_BASE;
        case OBJECT_REF_ROSTER_SLOT:
            return value + SCRIPT_REF_ROSTER_BASE;
    }
    return value;
}

CharacterCore* ReadScriptObject(void) {
    return ResolveScriptObject(ReadObjectRef());
}

i16 ReadObjectId(void) {
    i32 id = ReadObjectRef();
    CharacterCore* object = ResolveScriptObject(id);
    if (object == NULL) {
        return id;
    }
    return object->id;
}

i32 GetObjectMacca(i16 ref) {
    CharacterCore* character;
    if (ref == SCRIPT_REF_ROLLED_SPOILS) {
        strcpy(g_numberUnit, "\203}\203b\203J");
        return g_rolledMacca;
    }
    character = ResolveScriptObject(ref);
    if (character != NULL) {
        return character->macca;
    }
    return 0;
}

i32 GetObjectMagnetite(i16 ref) {
    CharacterCore* character;
    if (ref == SCRIPT_REF_ROLLED_SPOILS) {
        strcpy(g_numberUnit, "\202l\202`\202f");
        return g_rolledMagnetite;
    }
    character = ResolveScriptObject(ref);
    if (character != NULL) {
        return character->magnetite;
    }
    return 0;
}

ScriptContext* SetCurrentScript(ScriptContext* script) {
    ScriptContext* prev = g_curScript;
    g_curScript = script;
    return prev;
}

void StartScript(i16 file, i16 entry, ScriptContext* script) {
    SetCurrentScript(script);
    GotoScript(file, entry);
}

void StartScriptInCode(u32 code, i16 arg, i16 entry, ScriptContext* script) {
    i16 pc;
    SetCurrentScript(script);
    pc = GetScriptEntryOffset(code, entry);
    ScriptJumpWithArgs(code, pc, arg, entry);
}

void EndScript(ScriptContext* script) {
    UnwindCallFrames(script);
    CloseScriptWindows();
}

ScriptContext* AllocScriptContext(i16 mode, FieldActor* actor) {
    ScriptContext* script = AllocCleared(1, sizeof(ScriptContext));
    script->mode = mode;
    script->actor = actor;
    script->callStack = 0;
    ClearScriptPosition(script);
    return script;
}

ScriptContext* FreeScriptContext(ScriptContext* script) {
    EndScript(script);
    return FreeBlock(script);
}

ScriptContext* GetCurrentScript(void) {
    return g_curScript;
}

u8 ReadCodeByte(i32 code, u16* pos) {
    u8* data;
    if (code == 0) {
        return 0;
    }
    data = HandleReadPtr(code);
    return data[(*pos)++];
}

u16 ReadCodeWord(i32 code, u16* pos) {
    u16 word = ReadCodeByte(code, pos);
    word += ReadCodeByte(code, pos) << 8;
    return word;
}

u32 ReadCodeLong(i32 code, u16* pos) {
    u32 value = ReadCodeWord(code, pos);
    value += (u32)ReadCodeWord(code, pos) << 16;
    return value;
}

u16 ReadCodeChar(i32 code, u16* pos) {
    u16 lo;
    u16 c = ReadCodeByte(code, pos);
    if (!_ismbblead(c)) {
        return c;
    }
    lo = ReadCodeByte(code, pos);
    return (c << 8) + lo;
}

u16 ReadScriptChar(void) {
    u16 c;
    if (g_curScript == NULL) {
        return 0;
    }
    c = ReadCodeChar(g_curScript->codeBase, &g_curScript->pc);
    while (c == 0) {
        if (ReturnFromCall() != 0) {
            return 0;
        }
        c = ReadCodeChar(g_curScript->codeBase, &g_curScript->pc);
    }
    return c;
}

u8 ReadScriptByte(void) {
    return ReadCodeByte(g_curScript->codeBase, &g_curScript->pc);
}

u16 ReadScriptWord(void) {
    return ReadCodeWord(g_curScript->codeBase, &g_curScript->pc);
}

u32 ReadScriptLong(void) {
    return ReadCodeLong(g_curScript->codeBase, &g_curScript->pc);
}

u16 NextScriptChar(i16 window) {
    u16 c = TakeWindowDeferredChar(window);
    if (!c) {
        c = ReadScriptChar();
    }
    return c;
}

#ifdef GITEN_COMPAT
static b32 IsScriptTextChar(u16 ch) {
    i32 trail;

    if (ch <= SCRIPT_TEXT_SINGLE_BYTE_MAX) {
        return _ismbcprint(ch) != 0;
    }
    trail = ch & SCRIPT_TEXT_TRAIL_BYTE_MASK;
    return trail >= SCRIPT_TEXT_TRAIL_BYTE_MIN && trail <= SCRIPT_TEXT_TRAIL_BYTE_MAX
           && trail != SCRIPT_TEXT_TRAIL_BYTE_EXCLUDED;
}
#endif

i16 StepScript(i16 window, u16 ch) {
    i16 result;
#ifdef GITEN_COMPAT
    if (!IsScriptTextChar(ch)) {
#else
    if (!_ismbcprint(ch)) {
#endif
        return ExecScriptOpcode(window, ch);
    }
    if (!CaptureTextChar(ch)) {
        result = PutTextChar(window, ch, &g_textState, g_inChoices);
        if (result == SCRIPT_END) {
            return result;
        }
        AdvanceTextDelay();
        return result;
    }
    return 0;
}

i16 RunScript(i16 file, i16 entry, i16 window) {
    i16 result;
    StartScript(file, entry, AllocScriptContext(0, NULL));
    ResetTextStateInstant();
    do {
        result = StepNextScriptChar(window);
    } while (result >= 0);
    EndScript(GetCurrentScript());
    return window;
}

void RunCurrentScript(void) {
    i16 window;
    do {
        window = TopScriptWindow();
    } while (StepNextScriptChar(window) >= 0);
}

i16 RunScriptStep(i16 window) {
    i16 result;
    do {
        i16 top = TopScriptWindow();
        if (top >= 0) {
            window = top;
        }
        result = StepNextScriptChar(window);
    } while (result == SCRIPT_CONTINUE);
    return result;
}

i16 TickScript(i16 window) {
    if (TickTextDelay(0)) {
        return 0;
    }
    return RunScriptStep(window);
}

u16 RetakeDeferredChar(i16 window, i16 result, const char* caller) {
    i16 top;
    if (result != SCRIPT_DEFERRED_CHAR) {
        return 0;
    }
    top = GetScriptWindowOrDefault(window);
    return TakeWindowDeferredChar(top);
}
