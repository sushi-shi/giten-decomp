#include <rva.h>

#include <File/DataFile.h>
#include <File/DataFileKind.h>
#include <File/DataTableId.h>
#include <Game/ActionMark.h>
#include <Game/Actor.h>
#include <Game/ActorFlag.h>
#include <Game/Alignment.h>
#include <Game/AlignmentSide.h>
#include <Game/AnalyzeData.h>
#include <Game/AreaMap.h>
#include <Game/Attitude.h>
#include <Game/BattleEffect.h>
#include <Game/Character.h>
#include <Game/CharInfo.h>
#include <Game/Clock.h>
#include <Game/CombatantId.h>
#include <Game/Condition.h>
#include <Game/ConditionAge.h>
#include <Game/DemonTable.h>
#include <Game/DoorRegion.h>
#include <Game/EquipSlotIndex.h>
#include <Game/Familiarity.h>
#include <Game/Field.h>
#include <Game/FieldActor.h>
#include <Game/FieldLayer.h>
#include <Game/FieldMain.h>
#include <Game/FieldMap.h>
#include <Game/FieldObject.h>
#include <Game/FieldScreen.h>
#include <Game/FieldSight.h>
#include <Game/FieldSupport.h>
#include <Game/FieldView.h>
#include <Game/GameState.h>
#include <Game/ItemRecord.h>
#include <Game/ModeFlags.h>
#include <Game/ObjectRecord.h>
#include <Game/ObjectRecordId.h>
#include <Game/Party.h>
#include <Game/PartyAction.h>
#include <Game/PartyCommand.h>
#include <Game/RoomRegion.h>
#include <Game/Skill.h>
#include <Game/SkillUse.h>
#include <Game/StateStack.h>
#include <Game/Stats.h>
#include <Game/StatUpdate.h>
#include <Game/TargetFlags.h>
#include <Game/WorldMap.h>
#include <Gfx/ScreenMode.h>
#include <Gfx/ScreenSave.h>
#include <Gfx/TextureLoad.h>
#include <Gfx/Vram.h>
#include <Input/Mouse.h>
#include <Math/FieldSubcell.h>
#include <Math/Vec3.h>
#include <Mem/Handle.h>
#include <Platform/GameCalls.h>
#include <Script/EventFlags.h>
#include <Script/OwnedFlag.h>
#include <Script/Script.h>
#include <Ui/Hotspot.h>
#include <Util/BitSet.h>
#include <Util/Range.h>
#include <Util/WordList.h>

#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

static const i16 s_farCells[10][9] = {
    {FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_CENTER},
    {FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_ROW1_COL0,
     FIELD_SUBCELL_ROW1_COL2,
     FIELD_SUBCELL_ROW0_COL1,
     FIELD_SUBCELL_ROW0_COL2,
     FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW2_COL1,
     FIELD_SUBCELL_ROW2_COL2,
     FIELD_SUBCELL_ROW2_COL0},
    {FIELD_SUBCELL_ROW1_COL0,
     FIELD_SUBCELL_ROW1_COL2,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_ROW0_COL1,
     FIELD_SUBCELL_ROW0_COL2,
     FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW2_COL1,
     FIELD_SUBCELL_ROW2_COL2,
     FIELD_SUBCELL_ROW2_COL0},
    {FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW0_COL2,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_ROW1_COL0,
     FIELD_SUBCELL_ROW1_COL2,
     FIELD_SUBCELL_ROW0_COL1,
     FIELD_SUBCELL_ROW2_COL1,
     FIELD_SUBCELL_ROW2_COL2,
     FIELD_SUBCELL_ROW2_COL0},
    {FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW0_COL2,
     FIELD_SUBCELL_ROW2_COL0,
     FIELD_SUBCELL_ROW2_COL2,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_ROW1_COL0,
     FIELD_SUBCELL_ROW1_COL2,
     FIELD_SUBCELL_ROW0_COL1,
     FIELD_SUBCELL_ROW2_COL1},
    {FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW0_COL2,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_ROW2_COL0,
     FIELD_SUBCELL_ROW2_COL2,
     FIELD_SUBCELL_ROW1_COL0,
     FIELD_SUBCELL_ROW1_COL2,
     FIELD_SUBCELL_ROW0_COL1,
     FIELD_SUBCELL_ROW2_COL1},
    {FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW0_COL2,
     FIELD_SUBCELL_ROW1_COL0,
     FIELD_SUBCELL_ROW1_COL2,
     FIELD_SUBCELL_ROW2_COL0,
     FIELD_SUBCELL_ROW2_COL2,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_ROW0_COL1,
     FIELD_SUBCELL_ROW2_COL1},
    {FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW0_COL2,
     FIELD_SUBCELL_ROW1_COL0,
     FIELD_SUBCELL_ROW1_COL2,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_ROW2_COL0,
     FIELD_SUBCELL_ROW2_COL2,
     FIELD_SUBCELL_ROW0_COL1,
     FIELD_SUBCELL_ROW2_COL1},
    {FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW0_COL2,
     FIELD_SUBCELL_ROW0_COL1,
     FIELD_SUBCELL_ROW1_COL0,
     FIELD_SUBCELL_ROW1_COL2,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_ROW2_COL0,
     FIELD_SUBCELL_ROW2_COL2,
     FIELD_SUBCELL_ROW2_COL1},
    {FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW0_COL2,
     FIELD_SUBCELL_ROW0_COL1,
     FIELD_SUBCELL_ROW1_COL0,
     FIELD_SUBCELL_ROW1_COL2,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_ROW2_COL0,
     FIELD_SUBCELL_ROW2_COL2,
     FIELD_SUBCELL_ROW2_COL1},
};

static const i16 s_nearCells[10][9] = {
    {FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_CENTER},
    {FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_ROW1_COL0,
     FIELD_SUBCELL_ROW1_COL2,
     FIELD_SUBCELL_ROW0_COL1,
     FIELD_SUBCELL_ROW0_COL2,
     FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW0_COL1,
     FIELD_SUBCELL_ROW0_COL2},
    {FIELD_SUBCELL_ROW1_COL0,
     FIELD_SUBCELL_ROW1_COL2,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_ROW0_COL1,
     FIELD_SUBCELL_ROW0_COL2,
     FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW0_COL1,
     FIELD_SUBCELL_ROW0_COL2},
    {FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW0_COL2,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_ROW1_COL0,
     FIELD_SUBCELL_ROW1_COL2,
     FIELD_SUBCELL_ROW0_COL1,
     FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW0_COL1,
     FIELD_SUBCELL_ROW0_COL2},
    {FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW0_COL2,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_ROW1_COL2,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_ROW1_COL0,
     FIELD_SUBCELL_ROW1_COL2,
     FIELD_SUBCELL_ROW0_COL1,
     FIELD_SUBCELL_ROW0_COL0},
    {FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW0_COL2,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_ROW0_COL1,
     FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW1_COL0,
     FIELD_SUBCELL_ROW1_COL2,
     FIELD_SUBCELL_ROW0_COL1,
     FIELD_SUBCELL_ROW0_COL2},
    {FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW0_COL2,
     FIELD_SUBCELL_ROW1_COL0,
     FIELD_SUBCELL_ROW1_COL2,
     FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW0_COL2,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_ROW0_COL1,
     FIELD_SUBCELL_ROW0_COL1},
    {FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW0_COL2,
     FIELD_SUBCELL_ROW1_COL0,
     FIELD_SUBCELL_ROW1_COL2,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW0_COL2,
     FIELD_SUBCELL_ROW0_COL1,
     FIELD_SUBCELL_ROW0_COL1},
    {FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW0_COL2,
     FIELD_SUBCELL_ROW0_COL1,
     FIELD_SUBCELL_ROW1_COL0,
     FIELD_SUBCELL_ROW1_COL2,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW0_COL2,
     FIELD_SUBCELL_ROW0_COL1},
    {FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW0_COL2,
     FIELD_SUBCELL_ROW0_COL1,
     FIELD_SUBCELL_ROW1_COL0,
     FIELD_SUBCELL_ROW1_COL2,
     FIELD_SUBCELL_CENTER,
     FIELD_SUBCELL_ROW0_COL0,
     FIELD_SUBCELL_ROW0_COL2,
     FIELD_SUBCELL_ROW0_COL1},
};

static const i16 s_depthRise[8] = {0, 20, 12, 4, 0};

static i16 s_approachX[8] = {-40, -26, -16, -11, -8};

static i16 s_approachY[8] = {224, 120, 72, 48, 32};

static i16 s_facingSprite[VIEW_DIRECTION_COUNT] = {0, 1, 2, -1};

static i16 s_facingImageCodes[VIEW_DIRECTION_COUNT] = {
    FIELD_OBJECT_IMAGE_FRONT,
    FIELD_OBJECT_IMAGE_SIDE,
    FIELD_OBJECT_IMAGE_BACK,
    FIELD_OBJECT_IMAGE_SIDE_MIRRORED
};

static i16 s_encounterSpread[4] = {0, 0, 1, 2};

static u8 s_analyzed[0x40] = {0};

static i16 s_encounterGroups[FIELD_LAYER_COUNT] = {0};

u8 g_worldEncounterGroupSlots[FIELD_OBJECT_COUNT] = {0};

#define ENCOUNTER_ROW_SLOTS 9
static u8 s_encounterBuffer[0x100] = {0};

static FieldObject s_objects[FIELD_OBJECT_COUNT] = {0};

#define SIGHT_RADIUS 3
#define SIGHT_WIDTH (2 * SIGHT_RADIUS + 1)
static u8 s_sight[SIGHT_WIDTH][SIGHT_WIDTH] = {0};

static u8 s_familiarityCounts[0x200] = {0};

static ObjectRecord s_record = {0};

static u8 s_scriptSetBuffer[0x50] = {0};

static i16 s_encounterCount = 0;

static i16 s_fieldTableIndex = 0;

static i16 s_objectCheckBypass = 0;

static i16 s_objectRemovalDeferred = 0;

static b16 s_objectsFrozen = false;

static i16 s_encounterChanceBonus = 0;

static i32 s_encounterChoices = 0;

static i32 s_encounterWeights = 0;

static i32 s_encounterBlock = 0;

static i32 s_fieldTable = 0;

static i32 s_demonRecords = 0;

static i32 s_raceClasses = 0;

static i32 s_raceNames = 0;

static i32 s_pantheonNames = 0;

static i32 s_humanTitles = 0;

static i32 s_classNames = 0;

static u32 s_lastEncounterMinute = 0;

static u8* s_fieldEncounterWeights = NULL;

static i32 s_spawnTimer = 0;

static u16 s_spawnInterval = 0;

static FieldLayer s_layers[FIELD_LAYER_COUNT] = {0};

static FieldLayer s_savedLayers[FIELD_LAYER_COUNT] = {0};

static ScriptBlock* s_objectScripts = NULL;

static u8* s_scriptSets = NULL;

b16 InitFieldObjects(void) {
    i16 i;
    for (i = 0; i < FIELD_OBJECT_COUNT; i++) {
        s_objects[i].layer = FIELD_LAYER_NONE;
        s_objects[i].redraw = false;
        s_objects[i].vanishFrame = OBJECT_VANISH_IDLE;
        s_objects[i].script = NULL;
        InitWordList(&s_objects[i].actor.core.skills, 0);
    }
    ModifyEventFlag(EVENT_FLAG_BANK_LEVEL, LEVEL_FLAG_NO_ENEMIES, BIT_CHANGE_SET);
    return false;
}

void RemoveFieldObject(i16 index, b16 announce) {
    b16 queued = false;
    i16 i;
    if (announce != false && s_objects[index].layer != FIELD_LAYER_NONE) {
        if (!(s_objects[index].flagBank == 0 && s_objects[index].flagIndex == 0)
            && !(
                s_objects[index].flagBank == FIELD_OBJECT_NO_FLAG
                && s_objects[index].flagIndex == FIELD_OBJECT_NO_FLAG
            )) {
            ModifyEventFlag(
                s_objects[index].flagBank,
                s_objects[index].flagIndex,
                (u8)~s_objects[index].flagBank >> 7
            );
        }
        if (s_objects[index].event >= 0) {
            QueueObjectEvent(s_objects[index].event);
            queued = true;
        }
    }
    s_objects[index].layer = FIELD_LAYER_NONE;
    s_objects[index].redraw = false;
    s_objects[index].vanishFrame = OBJECT_VANISH_IDLE;
    s_objects[index].script = FreeScriptBlock(s_objects[index].script);
    s_objects[index].actor.hidden = false;
    ClearCondition(GetFieldObjectConditions(&s_objects[index]), CONDITION_ZOMBIE);
    RecreateWordList(&s_objects[index].actor.core.skills, 0);
    for (i = 0; i < FIELD_OBJECT_COUNT; i++) {
        if (s_objects[i].layer != FIELD_LAYER_NONE) {
            return;
        }
    }
    ModifyEventFlag(EVENT_FLAG_BANK_LEVEL, LEVEL_FLAG_NO_ENEMIES, BIT_CHANGE_SET);
    if (queued != false && !HasQueuedObjectEvents()) {
        MarkLevelEvent(g_party.field.pos.level);
    }
}

b16 ResetFieldObjects(void) {
    i16 i;
    for (i = 0; i < FIELD_OBJECT_COUNT; i++) {
        RemoveFieldObject(i, false);
    }
    ModifyEventFlag(EVENT_FLAG_BANK_LEVEL, LEVEL_FLAG_NO_ENEMIES, BIT_CHANGE_SET);
    s_objectsFrozen = false;
    return false;
}

b16 IsFieldActor(const void* actor) {
    i16 i;
    for (i = 0; i < FIELD_OBJECT_COUNT; i++) {
        if (&s_objects[i].actor == actor) {
            return true;
        }
    }
    return false;
}

b16 ExchangeObjectsFrozen(b16 frozen) {
    b16 old = s_objectsFrozen;
    s_objectsFrozen = frozen;
    return old;
}

i16 FindObjectOnLayer(i16 layer) {
    i16 i;
    for (i = 0; i < FIELD_OBJECT_COUNT; i++) {
        if (s_objects[i].layer == layer) {
            return i;
        }
    }
    return -1;
}

void SetObjectEventFlag(i16 index, u8 bank, u8 flag) {
    if (index >= 0 && index < FIELD_OBJECT_COUNT) {
        s_objects[index].flagBank = bank;
        s_objects[index].flagIndex = flag;
    }
}

i16 SpawnFieldObject(
    i16 layer,
    i16 x,
    i16 y,
    i16 direction,
    i16 kind,
    b16 alternate,
    i8 event,
    b16 fresh
) {
    i16 slot = FindObjectOnLayer(FIELD_LAYER_NONE);
    FILE* file;
    if (slot == -1) {
        return slot;
    }
    LoadObjectRecord(kind, &s_objects[slot]);
    s_objects[slot].slot = slot;
    s_objects[slot].event = event;
    s_objects[slot].redraw = false;
    s_objects[slot].vanishFrame = OBJECT_VANISH_IDLE;
    s_objects[slot].layer = layer;
    s_objects[slot].actor.byte21a = 0;
    s_objects[slot].actor.byte21b = 0;
    s_objects[slot].actor.pos.x = x;
    s_objects[slot].actor.pos.y = y;
    s_objects[slot].actor.direction = (u8)direction;
    s_objects[slot].actor.word21d = 0;
    s_objects[slot].actor.word221 = 0;
    s_objects[slot].actor.word21f = 0;
    s_objects[slot].actor.hidden = false;
    if (alternate != false) {
        file = OpenDataFile(0x6802, DATA_FILE_SCRIPT, 0);
    } else if (TestModeFlags(MODE_WORLD_MAP)) {
        file = OpenDataFile(0x6801, DATA_FILE_SCRIPT, 0);
    } else {
        file = OpenDataFile(0x6800, DATA_FILE_SCRIPT, 0);
    }
    s_objects[slot].script = ReadScriptBlock(s_objects[slot].script, file);
    s_objects[slot].script->id = SCRIPT_BLOCK_OBJECT;
    CloseDataFile(file);
    SetBit(GetFieldObjectFlags(&s_objects[slot]), ACTOR_FLAG_NOTICED);
    if (alternate != false) {
        SetBit(GetFieldObjectFlags(&s_objects[slot]), ACTOR_FLAG_ANCHORED);
    }
    if (fresh != false) {
        s_objects[slot].actor.core.macca = 0;
        s_objects[slot].actor.core.magnetite = 0;
        s_objects[slot].actor.core.pickItem = 0;
        s_objects[slot].actor.core.dropChance = 0;
        GetFieldObjectHpPool(&s_objects[slot])->cur = s_objects[slot].actor.core.level;
        SetCharacterExperience(&s_objects[slot].actor.core, s_objects[slot].actor.core.level);
    }
    SetObjectEventFlag(slot, FIELD_OBJECT_NO_FLAG, FIELD_OBJECT_NO_FLAG);
    ModifyEventFlag(EVENT_FLAG_BANK_LEVEL, LEVEL_FLAG_NO_ENEMIES, BIT_CHANGE_CLEAR);
    return slot;
}

i16 SpawnMapObject(i16 layer, i16 x, i16 y, i16 direction, i8 event) {
    i16 code = GetMapCellCode(x, y);
    DoorRegionData* table;
    i16 kind;
    if (code == REGION_NONE || code == -1) {
        return -1;
    }
    if (!IsObjectCell(code)) {
        return -1;
    }
    table = GetCellObjectTable(code);
    if (table == NULL) {
        return -1;
    }
    kind = LookupCellObject(table, layer);
    if (kind < HUMAN_ID_LIMIT || kind >= OBJECT_KIND_END) {
        return -1;
    }
    return SpawnFieldObject(layer, x, y, direction, kind, false, event, false);
}

i16 GetLiveObject(i16 index) {
    if (s_objectCheckBypass == 0) {
        if (index < 0 || index >= FIELD_OBJECT_COUNT || !IsFieldObjectActive(&s_objects[index])) {
            return -1;
        }
    }
    return index;
}

i16 RespawnFieldObject(i16 index, b16 alternate, i8 event, b16 fresh) {
    i16 live = GetLiveObject(index);
    i16 layer;
    i16 slot;
    if (live < 0) {
        return -1;
    }
    layer = FindLayerOfKind(s_objects[live].actor.core.id);
    if (layer < 0) {
        return -1;
    }
    slot = SpawnFieldObject(
        layer,
        s_objects[live].actor.pos.x,
        s_objects[live].actor.pos.y,
        s_objects[live].actor.direction,
        s_objects[live].actor.core.id,
        alternate,
        event,
        fresh
    );
    if (slot >= 0) {
        RequestObjectRedraw(live, MAP_COORD_NONE, MAP_COORD_NONE);
    }
    return slot;
}

void RequestAllObjectVanishes(void) {
    i16 i;
    for (i = 0; i < FIELD_OBJECT_COUNT; i++) {
        RequestObjectVanish(i);
    }
}

void RequestObjectVanish(i16 index) {
    if (index >= 0) {
        s_objects[index].vanishFrame = OBJECT_VANISH_PENDING;
    }
}

FieldObject* GetFieldObject(i16 index) {
    return &s_objects[index];
}

FieldActor* GetFieldActor(i16 index) {
    return &s_objects[index].actor;
}

void MarkObjectsOnMap(void) {
    i16 i;
    if (s_objectsFrozen == false) {
        for (i = 0; i < FIELD_OBJECT_COUNT; i++) {
            if (s_objects[i].layer != FIELD_LAYER_NONE) {
                MarkMapCell(MAP_MARK_OBJECT, s_objects[i].actor.pos.x, s_objects[i].actor.pos.y);
            }
        }
    }
}

MapCoord GetObjectCoord(i16 index) {
    MapCoord coord;
    coord.x = s_objects[index].actor.pos.x;
    coord.y = s_objects[index].actor.pos.y;
    return coord;
}

i16 GetObjectDirection(i16 index) {
    return s_objects[index].actor.direction;
}

i16 ExchangeObjectCheckBypass(i16 bypass) {
    i16 old = s_objectCheckBypass;
    s_objectCheckBypass = bypass;
    return old;
}

i16 FlushObjectRedraws(void) {
    i16 drawn = 0;
    i16 i;
    for (i = 0; i < FIELD_OBJECT_COUNT; i++) {
        if (s_objects[i].layer != FIELD_LAYER_NONE && s_objects[i].redraw != false) {
            s_objects[i].redraw = false;
            RedrawFieldView();
            drawn |= 1;
        }
    }
    return drawn;
}

i16 GetObjectLifeState(FieldObject* object) {
    if (object == NULL) {
        return OBJECT_LIFE_ABSENT;
    }
    if (object->layer == FIELD_LAYER_NONE) {
        return OBJECT_LIFE_ABSENT;
    }
    if (FindLayerOfKind(object->actor.core.id) < 0) {
        return OBJECT_LIFE_ABSENT;
    }
    return (GetFatalCondition(GetFieldObjectConditions(object)) != CONDITION_LIST_NO_MATCH)
           + OBJECT_LIFE_ACTIVE;
}

i16 GetObjectViewFacing(i16 viewDirection, i16 objectDirection) {
    return (objectDirection - viewDirection - VIEW_DIRECTION_HALF_TURN) & VIEW_DIRECTION_MASK;
}

MapCoord GetApproachOffset(i16 scale, i16 step) {
    MapCoord offset;
    offset.x = -80;
    offset.y = -80;
    if (step <= 0 && step >= -4) {
        offset.x = -(s_approachX[-step] * scale);
        offset.y = s_approachY[-step];
    }
    return offset;
}

b16 DrawFieldObject(FieldObject* object, u32 image, i16 index, i16 total, i16 drawn) {
    Vec3 cell;
    ScreenPoint point;
    i16 facing;
    i16 sprite;
    u32 frame;
    i16 redraw;
    if (!GetObjectLifeState(object)) {
        return false;
    }
    if (total > 9) {
        total = 9;
    }
    if (drawn > 8) {
        drawn = 8;
    }
    facing = GetObjectViewFacing(g_viewFacing, object->actor.direction);
    point = GetApproachOffset(g_viewLateral, g_viewDepth);
    sprite = s_facingSprite[facing];
    CellToField(g_viewLateral, g_viewDepth, FIELD_SUBCELL_CENTER, &cell);
    frame = GetLayerFrame(image, 0, cell.z);
    redraw = object->redraw != false;
    if (g_viewDepth == 0) {
        CellToField(g_viewLateral, 0, s_nearCells[total][drawn], &cell);
    } else {
        CellToField(g_viewLateral, g_viewDepth, s_farCells[total][drawn], &cell);
    }
    cell.y = point.y;
    point = ProjectFloorPoint(cell.x, cell.z);
    point.y += s_depthRise[-g_viewDepth] - 0x72;
    point.x = (i16)(point.x - 320) / 8;
    if (g_viewDepth == 0) {
        point.y = cell.y;
    }
    RefreshObjectDraw(sprite, point.x, point.y, g_viewDepth, redraw, object, frame, index);
    object->redraw = false;
    return true;
}

void DrawFieldObjects(void) {
    i16 total = 0;
    i16 drawn;
    i16 i;
    for (i = 0; i < FIELD_OBJECT_COUNT; i++) {
        if (CheckObjectState(i) >= OBJECT_SLOT_LIVE) {
            total += GetObjectLifeState(&s_objects[i]);
        }
    }
    drawn = 0;
    for (i = 0; i < FIELD_OBJECT_COUNT; i++) {
        if (CheckObjectState(i) >= OBJECT_SLOT_LIVE) {
            drawn +=
                DrawFieldObject(&s_objects[i], GetLayerImage(s_objects[i].layer), i, total, drawn);
        }
    }
}

i16 CheckObjectState(i16 index) {
    if (s_objects[index].layer == FIELD_LAYER_NONE) {
        return OBJECT_SLOT_FREE;
    }
    if (s_objects[index].actor.hidden == false) {
        return OBJECT_SLOT_LIVE;
    }
    if (s_objectRemovalDeferred) {
        DeferObjectRemoval();
        return OBJECT_SLOT_LIVE;
    }
    RemoveFieldObject(index, true);
    RequestObjectRedraw(index, MAP_COORD_NONE, MAP_COORD_NONE);
    return OBJECT_SLOT_REMOVED;
}

void RunFieldIdle(void) {
    i16 i;
    for (i = 0; i < FIELD_OBJECT_COUNT; i++) {
        if (CheckObjectState(i) >= OBJECT_SLOT_LIVE) {
            BuildSightGrid(
                s_objects[i].actor.pos.x,
                s_objects[i].actor.pos.y,
                s_objects[i].actor.direction
            );
            if (RunObjectStep(&s_objects[i], i)) {
                return;
            }
        }
    }
}

i16 FindObjectAt(i16 x, i16 y, i16 start, i16 mode, i16 kind) {
    i16 i;
    for (i = start; i < FIELD_OBJECT_COUNT; i++) {
        if (!IsFieldObjectActive(&s_objects[i])) {
            continue;
        }
        if (FindLayerOfKind(s_objects[i].actor.core.id) < 0) {
            continue;
        }
        if (GetFatalCondition(GetFieldObjectConditions(&s_objects[i]))) {
            continue;
        }
        if (x != s_objects[i].actor.pos.x || y != s_objects[i].actor.pos.y) {
            continue;
        }
        if (mode == OBJECT_MATCH_KIND && kind != s_objects[i].actor.core.id) {
            continue;
        }
        if (mode == OBJECT_MATCH_OTHER_KIND && kind == s_objects[i].actor.core.id) {
            continue;
        }
        return i;
    }
    return -1;
}

i16 CountObjectsAt(i16 x, i16 y, i16 mode, i16 kind) {
    i16 count = 0;
    i16 i = FindObjectAt(x, y, count, mode, kind);
    while (i != -1) {
        count++;
        i = FindObjectAt(x, y, i + 1, mode, kind);
    }
    return count;
}

i16 FindObjectAtParty(void) {
    MapCoord coord;
    coord = GetMapCoord();
    return FindObjectAt(coord.x, coord.y, 0, OBJECT_MATCH_ANY, 0);
}

void UpdateFieldObjects(void) {
    i16 i;
    for (i = 0; i < FIELD_OBJECT_COUNT; i++) {
        if (IsFieldObjectActive(&s_objects[i]) && s_objects[i].actor.pos.y >= 4) {
            RequestObjectVanish(i);
            s_objects[i].actor.hidden = true;
        }
    }
}

i16 ExchangeObjectRemovalDeferred(i16 deferred) {
    i16 old = s_objectRemovalDeferred;
    s_objectRemovalDeferred = deferred;
    return old;
}

void ClearObjectStuns(i16* cleared) {
    i16 i;
    for (i = 0; i < FIELD_OBJECT_COUNT; i++) {
        cleared[i] = 0;
        if (s_objects[i].layer != FIELD_LAYER_NONE && s_objects[i].actor.hidden != false) {
            cleared[i] = 1;
            ClearCondition(GetFieldObjectConditions(&s_objects[i]), CONDITION_ASH);
            ClearCondition(GetFieldObjectConditions(&s_objects[i]), CONDITION_DEAD);
            ClearCondition(GetFieldObjectConditions(&s_objects[i]), CONDITION_DYING);
            ClearCondition(GetFieldObjectConditions(&s_objects[i]), CONDITION_ZOMBIE);
        }
    }
}

void ApplyObjectConditions(i16* marked) {
    i16 i;
    for (i = 0; i < FIELD_OBJECT_COUNT; i++) {
        if (s_objects[i].layer != FIELD_LAYER_NONE && marked[i] != 0) {
            AddCondition(GetFieldObjectConditions(&s_objects[i]), CONDITION_DEAD);
        }
    }
}

i16 GetObjectsFrozen(void) {
    return s_objectsFrozen;
}

i16 GetObjectLifeStateAt(i16 index) {
    return GetObjectLifeState(&s_objects[index]);
}

MapCoord* GetObjectCoordPtr(i16 index) {
    return &s_objects[index].actor.pos;
}

i16 GetObjectSlot(i16 index) {
    return s_objects[index].slot;
}

i16 GetObjectVanishFrame(i16 index) {
    return s_objects[index].vanishFrame;
}

i16 GetObjectStateImageCode(i16 index) {
    FieldObject* object = &s_objects[index];
    i16 imageCode = FIELD_OBJECT_IMAGE_FRONT;
    if (object->redraw != false) {
        imageCode = FIELD_OBJECT_IMAGE_REACTION;
    } else if (object->vanishFrame != OBJECT_VANISH_IDLE) {
        imageCode = FIELD_OBJECT_IMAGE_LIT_FIRST | FIELD_OBJECT_IMAGE_REACTION;
    } else if (object->actor.hidden != false) {
        imageCode = FIELD_OBJECT_IMAGE_LIT_FIRST | FIELD_OBJECT_IMAGE_REACTION;
    } else if (object->actor.core.acting) {
        imageCode = FIELD_OBJECT_IMAGE_ACTING;
    }
    return imageCode;
}

i16 GetObjectFacingImageCode(i16 index) {
    FieldObject* object = &s_objects[index];
    i16 imageCode = s_facingImageCodes
        [GetObjectViewFacing(g_party.field.pos.direction, object->actor.direction)];
    if (object->redraw != false) {
        imageCode = FIELD_OBJECT_IMAGE_REACTION;
    } else if (object->vanishFrame != OBJECT_VANISH_IDLE) {
        imageCode = FIELD_OBJECT_IMAGE_LIT_FIRST | FIELD_OBJECT_IMAGE_REACTION;
    } else if (object->actor.hidden != false) {
        imageCode = FIELD_OBJECT_IMAGE_REACTION;
    } else if (object->actor.core.acting) {
        imageCode = FIELD_OBJECT_IMAGE_ACTING;
    }
    return imageCode;
}

i16 CountActiveObjects(void) {
    i16 count = 0;
    i16 i;
    for (i = 0; i < FIELD_OBJECT_COUNT; i++) {
        if (IsFieldObjectActive(&s_objects[i])) {
            count++;
        }
    }
    return count;
}

i16 AdvanceObjectVanishFrames(void) {
    i32 count = 0;
    i16 i;
    for (i = 0; i < FIELD_OBJECT_COUNT; i++) {
        if (s_objects[i].layer != FIELD_LAYER_NONE
            && s_objects[i].vanishFrame != OBJECT_VANISH_IDLE) {
            if (s_objects[i].vanishFrame == OBJECT_VANISH_PENDING) {
                s_objects[i].vanishFrame = OBJECT_VANISH_FIRST_FRAME;
            } else {
                s_objects[i].vanishFrame++;
            }
            if (s_objects[i].vanishFrame > OBJECT_VANISH_FRAME_COUNT) {
                s_objects[i].actor.hidden = true;
            }
            RedrawFieldView();
            count++;
        }
    }
    return count;
}

void CheckAllObjects(void) {
    i16 i;
    for (i = 0; i < FIELD_OBJECT_COUNT; i++) {
        CheckObjectState(i);
    }
}

i16 GetObjectLayer(i16 index) {
    return s_objects[index].layer;
}

static __inline u8 GetScriptSetFile(i16 set, i16 index) {
    return s_scriptSets[set * 3 + index];
}

void SaveFieldLayer(i16 layer) {
    i16 i;
    s_savedLayers[layer] = s_layers[layer];
    s_layers[layer].image = 0;
    for (i = 0; i < FIELD_LAYER_SCRIPT_COUNT; i++) {
        s_layers[layer].scripts[i] = NULL;
    }
}

void RestoreFieldLayer(i16 layer) {
    i16 i;
    s_layers[layer] = s_savedLayers[layer];
    s_savedLayers[layer].image = 0;
    for (i = 0; i < FIELD_LAYER_SCRIPT_COUNT; i++) {
        s_savedLayers[layer].scripts[i] = NULL;
    }
}

void ResetFieldLayer(i16 layer) {
    s_layers[layer].image = DropLayerImage(s_layers[layer].image);
    FreeLayerScripts(&s_layers[layer]);
    s_layers[layer].record.id = -1;
}

void LoadEnemyGroupSlot(i16 layer, i16 kind) {
    ImageRequest request;
    i32 size;
    struct BmpFile* data;
    i16 base;
    s_layers[layer].record.id = -1;
    if (kind < 0) {
        return;
    }
    LoadLayerRecord(kind, &s_layers[layer].record);
    base = s_layers[layer].record.imageIndex << 4;
    s_layers[layer].image = AllocLayerImage();
    request.file = base + 0x2002;
    request.variant = s_layers[layer].record.imageVariant;
    request.flags = 0;
    data = LoadImageFile(&request, &size);
    if (base == 0xb80) {
        LoadEnemyLayerFallbackPictures(data, layer, size);
    } else {
        LoadEnemyLayerTextures(data, layer, size);
    }
    FreeImageFile(data);
}

i16 GetLayerKind(i16 layer) {
    return s_layers[layer].record.id;
}

ScriptEntry FindLayerScriptEntry(i16 layerSlot, i16 file, i16 entry) {
    i16 layer;
    i16 i;
    FILE* fp;
    ScriptEntry none;
    ClearScriptEntry(&none);
    if (layerSlot == 0) {
        return none;
    }
    layer = layerSlot - 1;
    if (file == SCRIPT_BLOCK_OBJECT) {
        if (s_objectScripts == NULL) {
            fp = OpenDataFile(0x6800, DATA_FILE_SCRIPT, 0);
            s_objectScripts = ReadScriptBlock(s_objectScripts, fp);
            CloseDataFile(fp);
        }
        return MakeScriptEntry(s_objectScripts, entry);
    }
    if (GetLayerScript(&s_layers[layer], 0) == NULL) {
        LoadLayerScriptSet(&s_layers[layer], s_layers[layer].record.scriptSet);
    }
    for (i = 0; i < FIELD_LAYER_SCRIPT_COUNT; i++) {
        if (GetScriptBlockId(GetLayerScript(&s_layers[layer], i)) == file) {
            return MakeScriptEntry(GetLayerScript(&s_layers[layer], i), entry);
        }
    }
    return none;
}

void RefreshObjectDraw(
    i16 sprite,
    i16 x,
    i16 y,
    i16 depth,
    i16 force,
    FieldObject* object,
    u32 frame,
    i16 index
) {
    if (force != false) {
        RequestRefresh();
        return;
    }
    if (object->actor.hidden != false) {
        RequestRefresh();
    }
}

u32 GetLayerImage(i16 layer) {
    return s_layers[layer].image;
}

i16 FindLayerOfKind(i16 kind) {
    i16 i;
    for (i = 0; i < FIELD_LAYER_COUNT; i++) {
        if (s_layers[i].record.id == kind) {
            return i;
        }
    }
    return -1;
}

void FreeLayerScripts(FieldLayer* layer) {
    i16 i;
    if (layer != NULL) {
        for (i = FIELD_LAYER_SCRIPT_COUNT - 1; i >= 0; i--) {
            layer->scripts[i] = FreeScriptBlock(GetLayerScript(layer, i));
        }
    }
}

void LoadLayerScripts(FieldLayer* layer, i16 file, i16 kind, i16 first, i16 end) {
    FILE* fp = OpenDataFile(file, kind, 0);
    i16 i;
    if (fp != NULL) {
        for (i = first; i < end; i++) {
            layer->scripts[i] = ReadScriptBlock(GetLayerScript(layer, i), fp);
            GetLayerScript(layer, i)->id = (u8)(i - 0x20);
        }
    }
    CloseDataFile(fp);
}

void LoadLayerScriptSet(FieldLayer* layer, i16 set) {
    FILE* fp;
    if (s_scriptSets == NULL) {
        fp = OpenDataFile(DATA_TABLE_OBJECT_SCRIPT_SETS, DATA_FILE_TABLE, 0);
        ReadRawBlock(fp, s_scriptSetBuffer);
        s_scriptSets = s_scriptSetBuffer;
        CloseDataFile(fp);
    }
    LoadLayerScripts(layer, 0x6000, DATA_FILE_SCRIPT, 0, 0x10);
    if (GetScriptSetFile(set, 0) != 0xff) {
        LoadLayerScripts(layer, GetScriptSetFile(set, 0) + 0x6000, DATA_FILE_SCRIPT, 0, 0x10);
    }
    if (GetScriptSetFile(set, 1) != 0xff) {
        LoadLayerScripts(layer, GetScriptSetFile(set, 1) + 0x6000, DATA_FILE_SCRIPT, 0, 0x10);
    }
    if (GetScriptSetFile(set, 2) != 0xff) {
        LoadLayerScripts(layer, GetScriptSetFile(set, 2) + 0x6100, DATA_FILE_SCRIPT, 0, 0x10);
    }
    LoadLayerScripts(layer, layer->record.id, DATA_FILE_OBJECT_SCRIPT, 0, 0x10);
}

MapCoord RandomNearOffset(void);

static __inline void RestartEnemySpawnTimer(void) {
    s_spawnTimer = s_spawnInterval * 60;
}

void SetSpawnInterval(i16 seconds) {
    if (seconds == 0) {
        seconds = RandomAverage(0x28, 0x3c, 0);
    }
    s_spawnInterval = seconds;
    RestartEnemySpawnTimer();
}

i16 SpawnRandomEnemy(void) {
    MapCoord offset;
    i16 width;
    i16 height;
    i16 code;
    i16 layer;
    i16 tries;
    i16 x;
    i16 y;
    GetMapSize(&width, &height);
    code = GetPartyCellCode();
    if (!IsObjectCell(code)) {
        return -1;
    }
    layer = RandomAverage(0, 9, 0) & 1;
    if (GetLayerKind(layer) < 0) {
        layer ^= 1;
        if (GetLayerKind(layer) < 0) {
            return -1;
        }
    }
    if (FindObjectOnLayer(FIELD_LAYER_NONE) < 0) {
        return -1;
    }
    for (tries = 0; tries < 10; tries++) {
        offset = RandomNearOffset();
        x = offset.x + g_party.field.pos.x;
        y = offset.y + g_party.field.pos.y;
        x = WrapMapCoord(x, width);
        y = WrapMapCoord(y, height);
        if (!IsCellBlocked(g_party.field.pos.level, CELL_SCAN_TEST, x, y)
            && GetMapCellCode(x, y) == code) {
            break;
        }
    }
    if (tries >= 10) {
        return -1;
    }
    RequestFieldRefresh();
    return SpawnMapObject(layer, x, y, RandomAverage(0, 3, 0), FIELD_OBJECT_NO_EVENT);
}

MapCoord RandomNearOffset(void) {
    MapCoord offset;
    offset.x = RandomAverage(-3, 3, 0);
    offset.y = RandomAverage(-3, 3, 0);
    return offset;
}

i16 TickEnemySpawnTimer(void) {
    i32 timer = s_spawnTimer;
    if (timer != 0) {
        timer--;
        s_spawnTimer = timer;
    }
    if (timer == 0) {
        RestartEnemySpawnTimer();
        if (!IsEventFlagSet(EVENT_FLAG_BANK_LEVEL, LEVEL_FLAG_NO_ENEMIES)) {
            return SpawnRandomEnemy();
        }
    }
    return -1;
}

void TraceSight(i16 x, i16 y, i16 direction) {
    i16 step;
    i16 right;
    i16 left;
    i16 cellX;
    i16 cellY;
    i16 blocked;
    left = -SIGHT_RADIUS;
    right = SIGHT_RADIUS;
    for (step = 0; step >= -SIGHT_RADIUS; step--) {
        ScanSightRow(x, y, step, direction, &left, &right);
        cellX = x;
        cellY = y;
        OffsetMapCoord(&cellX, &cellY, direction, 0, step);
        blocked = GetMapWallKind(cellX, cellY, direction);
        if (blocked) {
            break;
        }
    }
}

#define MarkSightCell(x0, y0, x, y)                                                                \
    do {                                                                                           \
        (x) += SIGHT_RADIUS - (x0);                                                                \
        (y) += SIGHT_RADIUS - (y0);                                                                \
        if ((y) >= 0 && (x) >= 0) {                                                                \
            s_sight[(y)][(x)] = 1;                                                                 \
        }                                                                                          \
    } while (0)

void ScanSightRow(i16 x, i16 y, i16 step, i16 direction, i16* left, i16* right) {
    i16 side;
    i16 i;
    i16 cellX;
    i16 cellY;
    i16 blocked;
    for (i = 0; i >= *left; i--) {
        side = (direction - 1) & 3;
        cellX = x;
        cellY = y;
        OffsetMapCoord(&cellX, &cellY, direction, i, step);
        blocked = GetMapWallKind(cellX, cellY, side);
        MarkSightCell(x, y, cellX, cellY);
        if (blocked) {
            *left = i;
            break;
        }
    }
    for (i = 0; i <= *right; i++) {
        side = (direction + 1) & 3;
        cellX = x;
        cellY = y;
        OffsetMapCoord(&cellX, &cellY, direction, i, step);
        blocked = GetMapWallKind(cellX, cellY, side);
        MarkSightCell(x, y, cellX, cellY);
        if (blocked) {
            *right = i;
            break;
        }
    }
}

void BuildSightGrid(i16 x, i16 y, i16 facing) {
    i16 direction;
    memset(s_sight, 0, sizeof(s_sight));
    for (direction = facing; direction < facing + 4; direction++) {
        TraceSight(x, y, direction & 3);
    }
}

i16 GetSightCell(i16 x0, i16 y0, i16 x, i16 y) {
    x += SIGHT_RADIUS - x0;
    y += SIGHT_RADIUS - y0;
    if (x >= 0 && x < SIGHT_WIDTH && y >= 0 && y < SIGHT_WIDTH) {
        return s_sight[y][x];
    }
    return 0;
}

i16 IsPartyInSight(i16 x0, i16 y0) {
    MapCoord coord;
    coord = GetMapCoord();
    return GetSightCell(x0, y0, coord.x, coord.y);
}

i16 DirectionToParty(i16 x, i16 y) {
    MapCoord coord;
    i16 direction;
    coord = GetMapCoord();
    direction = RelativeDirection(x, y, coord.x, coord.y, VIEW_NORTH);
    if (x == coord.x && y == coord.y) {
        direction = TurnDirection(g_party.field.pos.direction, MOVE_BACK);
    }
    return direction;
}

void LoadEncounterWeights(void) {
    FILE* fp = OpenDataFile(DATA_TABLE_FIELD_ENCOUNTER_WEIGHTS, DATA_FILE_TABLE, 0);
    ReadRawBlock(fp, s_encounterBuffer);
    s_fieldEncounterWeights = s_encounterBuffer;
    CloseDataFile(fp);
}

i16 RollEncounterSlot(i16 row) {
    u8 roll = RandomUpTo(0xff);
    i16 i;
    for (i = 0; i < ENCOUNTER_ROW_SLOTS; i++) {
        if (roll <= s_fieldEncounterWeights[row * ENCOUNTER_ROW_SLOTS + i]) {
            break;
        }
    }
    return i;
}

b16 RequestFieldRefreshIfVisibleChange(b16 visible, b16 changed) {
    if (visible && changed) {
        RequestFieldRefresh();
        return true;
    }
    return false;
}

i16 ChoosePartySideMove(i16 x, i16 y, i16 direction) {
    MapCoord offset;
    i16 side;
    offset = RelativeOffset(x, y, direction, g_party.field.pos.x, g_party.field.pos.y);
    if (offset.x < 0) {
        side = MOVE_LEFT;
    } else if (offset.x > 0) {
        side = MOVE_RIGHT;
    } else {
        side = RandomUpTo(1) * 2 + 1;
    }
    return side;
}

b16 StepObjectTowardParty(FieldObject* object, i16 turn, const i16 stop) {
    i16 x;
    i16 y;
    b16 visible;
    b16 retried;
    i16 code;
    b16 turned;
    i16 direction;
    retried = false;
    if (TestFieldObjectFlag(object, ACTOR_FLAG_ANCHORED)) {
        return false;
    }
    code = GetMapCellCode(object->actor.pos.x, object->actor.pos.y);
    visible = GetPartyView(object->actor.pos.x, object->actor.pos.y);
    visible |= IsCellInView(object->actor.pos.x, object->actor.pos.y);
    while (true) {
        x = object->actor.pos.x;
        y = object->actor.pos.y;
        turned = false;
        direction = DirectionToParty(x, y);
        direction = TurnDirection(direction, turn);
        SetObjectDirection(object, direction, turned);
        if (!DistanceFromParty(x, y) && stop == OBJECT_PARTY_CELL_STOP) {
            return RequestFieldRefreshIfVisibleChange(visible, turned);
        }
        if (!WallStops(GetMapWallKind(x, y, direction), WALL_STOP_MOVEMENT)) {
            StepMapCoord(&x, &y, object->actor.direction, MOVE_FORWARD);
            WrapMapPosition(&x, &y);
            if (!CellCodeDiffers(code, x, y)
                && !IsCellBlocked(g_party.field.pos.level, CELL_SCAN_TEST, x, y)) {
                break;
            }
        }
        if (turn != MOVE_FORWARD || retried != false) {
            return RequestFieldRefreshIfVisibleChange(visible, turned);
        }
        retried = true;
        turn = ChoosePartySideMove(object->actor.pos.x, object->actor.pos.y, direction);
    }
    visible |= GetPartyView(x, y);
    object->actor.pos.x = x;
    object->actor.pos.y = y;
    object->actor.word21d = 1;
    if (!DistanceFromParty(x, y)) {
        InvalidateSelectedHotspot();
    }
    if (GetGameState() == GAME_STATE_FIELD) {
        ClearSelectedHotspot();
    }
    return RequestFieldRefreshIfVisibleChange(visible, true);
}

void FaceObjectToParty(FieldObject* object, i16 turn) {
    i16 x = object->actor.pos.x;
    i16 y = object->actor.pos.y;
    b16 turned = false;
    b16 view = GetPartyView(x, y);
    i16 direction = DirectionToParty(x, y);
    direction = TurnDirection(direction, turn);
    SetObjectDirection(object, direction, turned);
    RequestFieldRefreshIfVisibleChange(view, turned);
}

i16 DistanceToParty(FieldActor* actor) {
    MapCoord coord;
    coord = GetMapCoord();
    return GridDistance(actor->pos.x, actor->pos.y, coord.x, coord.y);
}

b16 IsWithinRange(i16 range) {
    i16 low = (range >> 4) & 15;
    MapCoord a;
    MapCoord b;
    i16 distance;
    range &= 0xf;
    a = GetFieldTargetCoord(g_actorId);
    b = GetFieldTargetCoord(g_targetId);
    distance = GridDistance(a.x, a.y, b.x, b.y);
    if (distance < low) {
        return false;
    }
    return distance <= range;
}

i16 UseObjectSkill(FieldObject* object, i16 skill) {
    b16 picked;
    i16 kind;
    picked = false;
    if (CheckSkillAvailability(skill, &object->actor.core) <= 0) {
        return -1;
    }
    kind = GetSkillKind(skill);
    if (kind == SKILL_KIND_RESTORE) {
        FieldSkillCandidate best, candidates[FIELD_OBJECT_COUNT];
        FieldObject* target;
        MapCoord coord;
        i16 count;
        i16 i;
        count = 0;
        for (i = 0; i < FIELD_OBJECT_COUNT; i++) {
            InitFieldSkillCandidate(&candidates[i]);
        }
        if (GetSkillValueB(GetSkillHeader(skill))) {
            for (i = 0; i < FIELD_OBJECT_COUNT; i++) {
                if (GetLiveObject(i) >= 0) {
                    target = GetFieldObject(i);
                    coord = GetObjectCoord(i);
                    if (GetSightCell(object->actor.pos.x, object->actor.pos.y, coord.x, coord.y)
                        && GetFieldObjectHpPool(object)->cur
                               <= (u16)((GetFieldObjectHpPool(object)->max >> 2) * 3)) {
                        SetFieldSkillCandidate(
                            &candidates[count],
                            i,
                            GetFieldObjectHpPool(object)->cur
                        );
                        count++;
                    }
                }
            }
        } else {
            for (i = 0; i < FIELD_OBJECT_COUNT; i++) {
                if (GetLiveObject(i) >= 0) {
                    target = GetFieldObject(i);
                    coord = GetObjectCoord(i);
                    if (GetSightCell(object->actor.pos.x, object->actor.pos.y, coord.x, coord.y)
                        && ConditionKindApplies(
                            GetSkillEffectCode(GetSkillHeader(skill)),
                            GetFieldObjectConditions(target)
                        )) {
                        SetFieldSkillCandidate(
                            &candidates[count],
                            i,
                            GetFieldObjectHpPool(object)->cur
                        );
                        count++;
                    }
                }
            }
        }
        InitFieldSkillCandidate(&best);
        for (i = 0; i < count; i++) {
            if (candidates[i].value < best.value) {
                SetFieldSkillCandidate(&best, candidates[i].index, candidates[i].value);
            }
        }
        if (best.index < 0) {
            return -1;
        }
        object->actor.core.pickObject = best.index;
        picked = true;
        g_targetId = object->actor.core.pickObject;
    }
    if (!GetFieldMarker() && !IsWithinRange(GetSkillAttackRange(skill))) {
        return -1;
    }
    if (IsSkillIdBlocked(&object->actor.core, skill) == true) {
        return -1;
    }
    return picked != false;
}

b16 ChooseObjectTarget(FieldObject* object);

b16 RunObjectStep(FieldObject* object, i16 index) {
    i16 scenes[ATTITUDE_COUNT];
    FieldActor* actor;
    i16 action;
    i16 tries;
    i16 slot;
    i16 result;
    i16 attitude;
    i16 scene;
    if (g_tickElapsed == 0) {
        return false;
    }
    if (HasTurnElapsed()) {
        AgeConditions(GetFieldObjectConditions(object), 1);
        RecoverConditions(&object->actor.core);
    }
    if (TickActionWait(GetFieldObjectActionWait(object), object->actor.core.actionSpeed)) {
        return false;
    }
    ResetActionWaitDelay(GetFieldObjectActionWait(object));
    if (GetPickBlockingCondition(GetFieldObjectConditions(object))) {
        return false;
    }
    ExchangeFieldActivity(true);
    actor = &object->actor;
    if (!DistanceToParty(actor)) {
        AlertActor(GetFieldActorCore(actor), ATTITUDE_VERY_HOSTILE);
    }
    StartScriptInCode(object->script->code, 0xff, 0, AllocScriptContext(1, actor));
    do {
        result = RunScriptStep(0);
    } while (result >= 0);
    RetakeDeferredChar(0, result, "\223G\215s\223\256\203t\203\215\201[");
    FreeScriptContext(GetCurrentScript());
    g_actorId = index;
    action = RunConditionActionScript(GetFieldActorCore(actor));
    if (action > 0) {
        if ((action & CONDITION_ACTION_MASK) == CONDITION_ACTION_NONE) {
            action = (action & CONDITION_ACTION_FLAGS_MASK) | CONDITION_ACTION_ATTACK_OPPONENT;
        }
        action = AdjustActorAction(index, action);
    }
    switch (object->actor.core.mode) {
        case ACTOR_MODE_ATTACK:
            if (action == ACTOR_ACTION_HANDLED || action == ACTOR_ACTION_ATTACK_QUEUED) {
                goto attack;
            }
            g_actorId = index;
            object->actor.core.mode = ACTOR_MODE_IDLE;
            SetFieldObjectPickRole(object, PICK_ROLE_ATTACK);
            SetFieldObjectPickTarget(
                object,
                GetFieldObjectEquipment(object)[EQUIP_SLOT_WEAPON].item
            );
            g_actionId = 1;
            tries = 0;
            for (;;) {
                slot = RollEncounterSlot(object->actor.core.encounterRow);
                if (slot >= 1 && slot <= OBJECT_SKILL_COUNT) {
                    g_actionId = object->skills[slot - 1];
                    object->actor.core.pickTarget = g_actionId;
                    object->actor.core.pickTargetHigh = 1;
                    SetFieldObjectPickRole(object, PICK_ROLE_MAGIC);
                    result = UseObjectSkill(object, g_actionId);
                    if (result < 0) {
                        if (++tries < 4) {
                            continue;
                        }
                        g_actionId = 1;
                        SetFieldObjectPickRole(object, PICK_ROLE_ATTACK);
                        SetFieldObjectPickTarget(
                            object,
                            GetFieldObjectEquipment(object)[EQUIP_SLOT_WEAPON].item
                        );
                    } else if (result != 0) {
                        action = 2;
                        goto attack;
                    }
                } else {
                    object->actor.core.mode = ACTOR_MODE_IDLE;
                    SetFieldObjectPickRole(object, PICK_ROLE_ATTACK);
                    SetFieldObjectPickTarget(
                        object,
                        GetFieldObjectEquipment(object)[EQUIP_SLOT_WEAPON].item
                    );
                    g_actionId = 1;
                }
                if (GetFieldMarker() || IsWithinRange(GetSkillAttackRange(g_actionId))) {
                    goto attack;
                }
                if (++tries >= 4) {
                    StepObjectTowardParty(object, MOVE_FORWARD, OBJECT_PARTY_CELL_STOP);
                    break;
                }
            }
            break;
        attack:
            FaceObjectToParty(object, MOVE_FORWARD);
            GetFieldObjectActionWait(object)->ready = ACTION_UNMARKED;
            if (action < 2) {
                ChooseObjectTarget(object);
                break;
            }
            if (!PushPromptState(0, 0, 200, 450, 0)) {
                g_targetId = object->actor.core.pickObject;
            }
            break;
        case ACTOR_MODE_FLEE:
            StepObjectTowardParty(object, MOVE_BACK, OBJECT_PARTY_CELL_CONTINUE);
            break;
        case ACTOR_MODE_STEP_INTO_RANGE:
            StepObjectTowardParty(object, MOVE_FORWARD, OBJECT_PARTY_CELL_CONTINUE);
            break;
        case ACTOR_MODE_APPROACH:
        case ACTOR_MODE_STEP_CLOSER:
            StepObjectTowardParty(object, MOVE_FORWARD, OBJECT_PARTY_CELL_STOP);
            break;
        case ACTOR_MODE_CIRCLE_AROUND:
            StepObjectTowardParty(object, RandomUpTo(1) * 2 + 1, OBJECT_PARTY_CELL_CONTINUE);
            break;
        case ACTOR_MODE_WANDER:
            StepObjectTowardParty(object, RandomUpTo(3), OBJECT_PARTY_CELL_CONTINUE);
            break;
        case ACTOR_MODE_TALK:
            scenes[ATTITUDE_PLEADING] = 3;
            scenes[ATTITUDE_FRIENDLY] = 1;
            scenes[ATTITUDE_VERY_HOSTILE] = -1;
            scenes[ATTITUDE_HOSTILE] = 2;
            scenes[ATTITUDE_NORMAL] = -1;
            if (IsEventFlagSet(EVENT_FLAG_BANK_OWNED, OWNED_DCS_V1_0)
                && IsEventFlagSet(EVENT_FLAG_BANK_OWNED, OWNED_DCS_MABUDACHI)) {
                object->actor.core.mode = ACTOR_MODE_IDLE;
                break;
            }
            attitude = object->actor.core.attitude;
            if (attitude < ATTITUDE_PLEADING || attitude > ATTITUDE_NORMAL) {
                attitude = ATTITUDE_HOSTILE;
            }
            scene = scenes[attitude];
            if (scene == -1) {
                scene = 2;
            }
            StartActorScene(0xe2, scene, index, actor);
            break;
    }
    RequestObjectRedraw(object->slot, object->actor.pos.x, object->actor.pos.y);
    return true;
}

b16 BeginPartyTargetSkill(CharacterCore* character);

b16 ChooseObjectTarget(FieldObject* object) {
    CharacterCore* member;
    i16 candidates[PARTY_SIZE];
    i16 count;
    i16 i;
    i16 target;
    if (object->actor.core.id == OBJECT_RECORD_PRIMROSE) {
        target = FindPartyPositionOfId(OBJECT_RECORD_MARDUK);
        if (target != -1) {
            if (PushPromptState(0, 0, 200, 450, 0)) {
                return true;
            }
            g_targetId = PartyCombatantId(target);
            object->actor.core.pickObject = g_targetId;
            return true;
        }
    }
    if (GetPickBlockingCondition(GetFieldObjectConditions(object))) {
        return false;
    }
    if (BeginPartyTargetSkill(&object->actor.core)) {
        return true;
    }
    count = 0;
    for (i = 0; i < PARTY_SIZE; i++) {
        member = GetPartyCharacter(i);
        if (member != NULL && !GetDisablingCondition(GetCharacterConditions(member))
            && TestCharacterFlag(member, ACTOR_FLAG_INVISIBLE) != true) {
            candidates[count++] = i;
        }
    }
    if (count == 0) {
        for (i = 0; i < PARTY_SIZE; i++) {
            member = GetPartyCharacter(i);
            if (member != NULL && !GetFatalCondition(GetCharacterConditions(member))) {
                candidates[count++] = i;
            }
        }
        if (count == 0) {
            return false;
        }
    }
    target = candidates[RandomUpTo(--count)];
    if (!PushPromptState(0, 0, 200, 450, 0)) {
        g_targetId = PartyCombatantId(target);
        object->actor.core.pickObject = g_targetId;
    }
    return true;
}

b16 BeginPartyTargetSkill(CharacterCore* character) {
    i16 flags;
    if (character->pickRole != PICK_ROLE_MAGIC) {
        return false;
    }
    flags = GetSkillTargetFlags(character->pickTarget);
    if (!TargetFlagsSelectActorGroup(flags) && !(flags & (TARGET_ACTOR_SIDE | TARGET_SELF))) {
        return false;
    }
    if (!PushPromptState(0, 0, 200, 450, 0)) {
        g_targetId = g_actorId;
        character->pickObject = g_targetId;
    }
    return true;
}

static __inline const DemonTable* ReadDemonTable(void) {
    return HandleReadPtr(s_demonRecords);
}

void LoadDemonTables(void) {
    FILE* fp = OpenDataFile(DATA_TABLE_DEMONS, DATA_FILE_TABLE, 0);
    s_demonRecords = ReadCryptHandle(fp);
    s_raceClasses = ReadCryptHandle(fp);
    s_raceNames = ReadCryptHandle(fp);
    s_pantheonNames = ReadCryptHandle(fp);
    s_humanTitles = ReadCryptHandle(fp);
    s_classNames = ReadCryptHandle(fp);
    CloseDataFile(fp);
}

i16 GetDemonRace(i16 id) {
    return ReadDemonTable()->entries[id].race;
}

i16 GetDemonPantheon(i16 id) {
    return ReadDemonTable()->entries[id].pantheon;
}

i16 GetDemonLevel(i16 id) {
    return ReadDemonTable()->entries[id].level;
}

i16 GetDemonFlagLow(i16 id) {
    u8 flags = ReadDemonTable()->entries[id].flags;
    if (flags & DEMON_FLAG_LOW_UNAVAILABLE) {
        return FUSION_FLAG_UNAVAILABLE;
    }
    return (u8)(flags & DEMON_FLAG_LOW_VALUE);
}

i16 GetDemonFlagHigh(i16 id) {
    u8 flags = ReadDemonTable()->entries[id].flags;
    if (flags & DEMON_FLAG_HIGH_UNAVAILABLE) {
        return FUSION_FLAG_UNAVAILABLE;
    }
    return (u8)((flags & DEMON_FLAG_HIGH_VALUE) >> DEMON_FLAG_HIGH_SHIFT);
}

i16 GetDemonCount(void) {
    return ReadDemonTable()->count;
}

i16 GetRaceClass(i16 race) {
    const u8* classes = HandleReadPtr(s_raceClasses);
    return classes[race];
}

i16 GetDemonClass(i16 id) {
    return GetRaceClass(GetDemonRace(id));
}

static __inline char* ReadDemonName(i32 handle, i16 index) {
    DemonNameTable* table = HandleReadPtr(handle);
    return OffsetBy(table, table->offsets[index]);
}

char* GetDemonRaceName(i16 id) {
    i16 race = GetDemonRace(id);
    return ReadDemonName(s_raceNames, race);
}

char* GetDemonClassName(i16 id) {
    i16 cls = GetDemonClass(id);
    return ReadDemonName(s_classNames, cls);
}

char* GetDemonPantheonName(i16 id) {
    i16 index = GetDemonPantheon(id);
    return ReadDemonName(s_pantheonNames, index);
}

char* GetHumanTitleName(i16 index) {
    return ReadDemonName(s_humanTitles, index);
}

char* CopyObjectRecordName(i16 id, char* destination) {
    strcpy(destination, GetObjectRecordName(id));
    return destination;
}

i16 FindStrongestOfRace(i16 maxLevel, i16 race) {
    i16 count = GetDemonCount();
    i16 i;
    i16 bestLevel = -1;
    i16 best = -1;
    i16 level;
    for (i = HUMAN_ID_LIMIT; i < count; i++) {
        if (GetDemonRace(i) == race) {
            level = GetDemonLevel(i);
            if (level <= maxLevel && bestLevel < level) {
                bestLevel = level;
                best = i;
            }
        }
    }
    return best;
}

i16 FindDemonOfRace(i16 maxLevel, i16 race) {
    i16 best = FindStrongestOfRace(maxLevel, race);
    i16 count;
    i16 i;
    i16 bestLevel;
    i16 level;
    if (best != -1) {
        return best;
    }
    count = GetDemonCount();
    best = -1;
    bestLevel = 500;
    for (i = HUMAN_ID_LIMIT; i < count; i++) {
        if (GetDemonRace(i) == race) {
            level = GetDemonLevel(i);
            if (bestLevel > level) {
                bestLevel = level;
                best = i;
            }
        }
    }
    return best;
}

i16 FindStrongestOfClass(i16 maxLevel, i16 cls) {
    i16 count = GetDemonCount();
    i16 i;
    i16 bestLevel = -1;
    i16 best = -1;
    i16 level;
    for (i = HUMAN_ID_LIMIT; i < count; i++) {
        level = GetDemonLevel(i);
        if (level <= maxLevel && GetDemonFlagLow(i) != FUSION_FLAG_UNAVAILABLE
            && GetDemonClass(i) == cls && bestLevel < level) {
            bestLevel = level;
            best = i;
        }
    }
    return best;
}

i16 FindNextOfRace(i16 id, i16 wrap) {
    i16 count = GetDemonCount();
    i16 race = GetDemonRace(id);
    i16 bestLevel = 0x7fff;
    i16 best = bestLevel;
    i16 level = GetDemonLevel(id);
    i16 i;
    i16 other;
    for (i = HUMAN_ID_LIMIT; i < count; i++) {
        other = GetDemonLevel(i);
        if (other > level && GetDemonRace(i) == race && bestLevel > other) {
            bestLevel = other;
            best = i;
        }
    }
    if (best < 0x7fff) {
        return best;
    }
    if (wrap == 0) {
        return id;
    }
    bestLevel = 0x7fff;
    best = 0x7fff;
    for (i = HUMAN_ID_LIMIT; i < count; i++) {
        other = GetDemonLevel(i);
        if (other > -1 && GetDemonRace(i) == race && bestLevel > other) {
            bestLevel = other;
            best = i;
        }
    }
    if (best == 0x8000) {
        best = -1;
    }
    return best;
}

i16 ScaleLevelGap(i16 a, i16 b) {
    i16 gap = (a - b) * 42;
    gap /= 20;
    if (gap < -128) {
        gap = -128;
    } else if (gap > 127) {
        gap = 127;
    }
    return gap;
}

static __inline void RecalcObjectStats(FieldObject* object) {
    ClearStatModifiers(&object->actor.core.stats);
    RecalcEquippedStatTotals(&object->actor.core.stats, GetFieldObjectEquipment(object));
    RecalcDerivedStats(&object->actor.core);
    ResetBattleStatsToBase(&object->actor.core);
}

void InitObjectFromRecord(FieldObject* object, const ObjectRecord* record) {
    i16 i;
    memset(object, 0, sizeof(FieldObject));
    object->actor.core.id = record->id;
    strncpy(object->actor.core.namePrefix, record->name, sizeof(object->actor.core.namePrefix));
    object->actor.core.macca = record->macca;
    object->actor.core.magnetite = record->magnetite;
    object->actor.core.level = record->level;
    object->actor.core.title = 0;
    SetCharacterExperience(&object->actor.core, record->experience);
    object->actor.core.unknownIdentityByte = record->flags.unknownObjectBits;
    object->actor.core.pantheon = GetDemonPantheon(record->id);
    object->actor.core.alignmentLevelB = ScaleLevelGap(record->alignB[0], record->alignB[1]);
    object->actor.core.alignmentLevelA = ScaleLevelGap(record->alignA[0], record->alignA[1]);
    object->actor.core.levelBonus = record->levelBonus;
    object->actor.core.hundredths = 0;
    object->actor.core.stats.base[STAT_INTUITION] = record->stats[STAT_INTUITION];
    object->actor.core.stats.base[STAT_MENTAL_STRENGTH] = record->stats[STAT_MENTAL_STRENGTH];
    object->actor.core.stats.base[STAT_MAGIC] = record->stats[STAT_MAGIC];
    object->actor.core.stats.base[STAT_INTELLIGENCE] = record->stats[STAT_INTELLIGENCE];
    object->actor.core.stats.base[STAT_STRENGTH] = record->stats[STAT_STRENGTH];
    object->actor.core.stats.base[STAT_VITALITY] = record->stats[STAT_VITALITY];
    object->actor.core.stats.base[STAT_PROTECTION] = record->stats[STAT_PROTECTION];
    object->actor.core.stats.base[STAT_AGILITY] = record->stats[STAT_AGILITY];
    object->actor.core.stats.base[STAT_DEXTERITY] = record->stats[STAT_DEXTERITY];
    object->actor.core.stats.base[STAT_CHARM] = record->stats[STAT_CHARM];
    object->actor.core.stats.base[STAT_FORTUNE] = record->stats[STAT_FORTUNE];
    object->actor.core.actionSpeed = record->actionSpeed;
    GetFieldObjectActionWait(object)->remaining = ACTION_WAIT_RESET - RandomAverage(0, 100, 0);
    for (i = 0; i < sizeof(object->actor.core.battleTally); i++) {
        SetCharacterBattleTally(&object->actor.core, i, 0);
    }
    SetItemSlotItem(
        &GetFieldObjectEquipment(object)[EQUIP_SLOT_HEAD],
        record->equipmentItems[EQUIP_SLOT_HEAD]
    );
    SetItemSlotItem(
        &GetFieldObjectEquipment(object)[EQUIP_SLOT_BODY],
        record->equipmentItems[EQUIP_SLOT_BODY]
    );
    SetItemSlotItem(
        &GetFieldObjectEquipment(object)[EQUIP_SLOT_ARMS],
        record->equipmentItems[EQUIP_SLOT_ARMS]
    );
    SetItemSlotItem(
        &GetFieldObjectEquipment(object)[EQUIP_SLOT_LEGS],
        record->equipmentItems[EQUIP_SLOT_LEGS]
    );
    SetItemSlotItem(
        &GetFieldObjectEquipment(object)[EQUIP_SLOT_ACCESSORY],
        record->equipmentItems[EQUIP_SLOT_ACCESSORY]
    );
    SetItemSlotItem(
        &GetFieldObjectEquipment(object)[EQUIP_SLOT_WEAPON],
        record->equipmentItems[EQUIP_SLOT_WEAPON]
    );
    SetItemSlotItem(
        &GetFieldObjectEquipment(object)[EQUIP_SLOT_GUN],
        record->equipmentItems[EQUIP_SLOT_GUN]
    );
    SetItemSlotItem(
        &GetFieldObjectEquipment(object)[EQUIP_SLOT_AMMO],
        record->equipmentItems[EQUIP_SLOT_AMMO]
    );
    if (GetFieldObjectEquipment(object)[EQUIP_SLOT_GUN].item < 1) {
        EmptyItemSlot(&GetFieldObjectEquipment(object)[EQUIP_SLOT_GUN]);
        GetFieldObjectEquipment(object)[EQUIP_SLOT_GUN].attachment = GEM_ITEM_INDEX_NONE;
        EmptyItemSlot(&GetFieldObjectEquipment(object)[EQUIP_SLOT_AMMO]);
        GetFieldObjectEquipment(object)[EQUIP_SLOT_AMMO].attachment = GEM_ITEM_INDEX_NONE;
    } else if (GetFieldObjectEquipment(object)[EQUIP_SLOT_AMMO].item < 1) {
        EmptyItemSlot(&GetFieldObjectEquipment(object)[EQUIP_SLOT_AMMO]);
        GetFieldObjectEquipment(object)[EQUIP_SLOT_AMMO].attachment = GEM_ITEM_INDEX_NONE;
    } else {
        GetFieldObjectEquipment(object)[EQUIP_SLOT_AMMO].quantity =
            GetItemMagazineSize(GetFieldObjectEquipment(object)[EQUIP_SLOT_GUN].item);
    }
    NormalizeEquipSlots(&object->actor.core);
    for (i = 0; i < sizeof(GetConditionBits(GetFieldObjectConditions(object))); i++) {
        GetConditionBits(GetFieldObjectConditions(object))[i] = 0;
    }
    for (i = 0; i < sizeof(object->actor.core.personalFlags); i++) {
        GetFieldObjectFlags(object)[i] = 0;
    }
    object->actor.core.unknownRecordState = 1;
    object->actor.core.acting = false;
    object->actor.core.unknownRecordWord = 0x11;
    object->actor.core.attitude = ATTITUDE_NORMAL;
    object->actor.core.triggerRange = record->flags.triggerRange;
    object->actor.core.mode = ACTOR_MODE_NONE;
    object->actor.core.fieldState = 0;
    object->actor.core.encounterRow = record->encounterRow;
    object->actor.core.shield = 0;
    for (i = 0; i < sizeof(object->actor.core.resistance); i++) {
        object->actor.core.resistance[i] = record->resistance[i];
    }
    object->actor.core.moonRow = record->moonRow;
    object->actor.core.equipGroup = record->equipGroup;
    object->actor.core.pickFlags.recordFlagA = record->flags.pickFlagA;
    object->actor.core.pickFlags.recordFlagB = record->flags.pickFlagB;
    object->actor.core.pickFlags.itemSkill = false;
    object->actor.core.dropChance = record->dropChance;
    object->actor.core.pickItem = record->pickItem;
    for (i = 0; i < AFFILIATION_COUNT; i++) {
        SetCharacterAffiliation(&object->actor.core, i, record->affiliation[i]);
    }
    RecreateWordList(&object->actor.core.skills, OBJECT_SKILL_COUNT);
    for (i = 0; i < OBJECT_SKILL_COUNT; i++) {
        SetWord(&object->actor.core.skills, i, record->skills[i]);
        object->skills[i] = record->skills[i];
    }
    object->actor.core.battleStats[BATTLE_STAT_WEAPON_LEVEL] = 0;
    object->actor.core.battleStats[BATTLE_STAT_GUN_LEVEL] = 0;
    object->actor.core.battleStats[BATTLE_STAT_MAGIC_LEVEL] = 0;
    object->actor.core.battleStats[BATTLE_STAT_DEMON_INTERACTION_LEVEL] = 0;
    RecalcObjectStats(object);
    InitCurMax(GetFieldObjectHpPool(object), record->hp);
    InitCurMax(GetFieldObjectMpPool(object), record->mp);
    if (object->actor.core.id == OBJECT_RECORD_DOPPELGANGER) {
        CopyFirstCharacterIntoObject(object);
    }
}

void CopyFirstCharacterIntoObject(FieldObject* object) {
    CharacterCore* firstCharacter = GetCharacterCore(GetCharacters());
    object->actor.core.level = firstCharacter->level;
    object->actor.core.title = firstCharacter->title;
    object->actor.core.gender = object->actor.core.unknownIdentityByte =
        firstCharacter->unknownIdentityByte;
    object->actor.core.stats = firstCharacter->stats;
    GetFieldObjectActionWait(object)->remaining = GetCharacterActionWait(firstCharacter)->remaining;
    RecalcObjectStats(object);
    InitCurMax(GetFieldObjectHpPool(object), GetCharacterHpPool(firstCharacter)->max);
    InitCurMax(GetFieldObjectMpPool(object), GetCharacterMpPool(firstCharacter)->max);
}

void LoadObjectRecord(i16 kind, FieldObject* object) {
    ReadObjectRecord(kind);
    InitObjectFromRecord(object, &s_record);
}

void ReadObjectRecord(i16 kind) {
    FILE* fp = OpenDataFile(kind + 0x2000, DATA_FILE_OBJECT, 0);
    ReadCryptRecord(fp, &s_record);
    CloseDataFile(fp);
}

i16 GetObjectRecordScriptSet(i16 kind) {
    ReadObjectRecord(kind);
    return s_record.scriptSet;
}

char* GetObjectRecordName(i16 kind) {
    ReadObjectRecord(kind);
    return s_record.name;
}

ObjectPicture GetObjectRecordPicture(i16 kind) {
    ObjectPicture picture;
    ReadObjectRecord(kind);
    picture.index = s_record.imageIndex;
    picture.variant = s_record.imageVariant;
    return picture;
}

void LoadLayerRecord(i16 kind, ObjectRecord* out) {
    if (out != NULL) {
        ReadObjectRecord(kind);
        memcpy(out, &s_record, sizeof(s_record));
    }
}

void ReadRecordIfWanted(FILE* fp, void* out) {
    if (out != NULL) {
        ReadCryptRecord(fp, out);
    }
}

i32 ReadObjectRecordField(i16 kind, i16 offset, i16 size) {
    u8 buffer[sizeof(ObjectRecord)];
    FILE* fp = OpenDataFile(kind + 0x2000, DATA_FILE_OBJECT, 0);
    ReadCryptRecord(fp, buffer);
    CloseDataFile(fp);
    if (size < 2) {
        return buffer[offset];
    }
    if (size < 4) {
        return *(i16*)(buffer + offset);
    }
    return *(i32*)(buffer + offset);
}

void SetFamiliarityCount(i16 id, i16 count) {
    s_familiarityCounts[id] = ClampShort(count, 0, UCHAR_MAX);
}

i16 GetFamiliarityCount(i16 id) {
    return s_familiarityCounts[id];
}

void AddFamiliarityCount(i16 id, i16 delta) {
    delta += GetFamiliarityCount(id);
    SetFamiliarityCount(id, delta);
}

void RefreshFamiliarity(CharacterCore* character) {
    i16 value;
    i16 leaderLevel;
    if (TestCharacterFlag(character, ACTOR_FLAG_POINTS_READY)) {
        return;
    }
    value = GetFamiliarityCount(character->id) / 8;
    character->familiarity = ClampShort(value, 0, FAMILIARITY_MAX);
    leaderLevel = GetRosterLeader()->core.level;
    value = leaderLevel - character->level;
    character->levelGap = ClampShort(value, 0, UCHAR_MAX);
    SetCharacterFlag(character, ACTOR_FLAG_POINTS_READY);
}

void SetLevelGap(CharacterCore* character, i16 gap) {
    RefreshFamiliarity(character);
    character->levelGap = ClampShort(gap, 0, UCHAR_MAX);
}

void AddLevelGap(CharacterCore* character, i16 delta) {
    RefreshFamiliarity(character);
    SetLevelGap(character, character->levelGap + delta);
}

i16 GetFamiliarity(CharacterCore* character) {
    i16 familiarity;
    RefreshFamiliarity(character);
    familiarity = character->familiarity;
    if (!IsEventFlagSet(EVENT_FLAG_BANK_OWNED, OWNED_DCS_MABUDACHI)) {
        familiarity += 2;
    }
    return familiarity;
}

void SetFamiliarity(CharacterCore* character, i16 familiarity) {
    RefreshFamiliarity(character);
    character->familiarity = ClampShort(familiarity, 0, FAMILIARITY_MAX);
}

void AddFamiliarity(CharacterCore* character, i16 delta) {
    delta += GetFamiliarity(character);
    SetFamiliarity(character, delta);
}

static __inline i32 RollCharacterFunds(CharacterCore* character) {
    i32 score = character->level * 10;
    score += RandomUpTo(10);
    return score;
}

i32 RollCharacterMagnetite(CharacterCore* character) {
    return RollCharacterFunds(character);
}

i32 RollCharacterMacca(CharacterCore* character) {
    return RollCharacterFunds(character);
}

i16 AlignmentConflicts(const CharacterCore* character) {
    i16 leaderClass;
    i16 characterClass;
    if (character == NULL) {
        return -1;
    }
    leaderClass = AlignmentClass(GetAlignmentLevelA(&GetRosterLeader()->core));
    characterClass = AlignmentClass(GetAlignmentLevelA(character));
    if ((characterClass < ALIGNMENT_NEUTRAL && leaderClass >= ALIGNMENT_NEUTRAL)
        || (characterClass >= ALIGNMENT_NEUTRAL && leaderClass < ALIGNMENT_NEUTRAL)) {
        return -1;
    }
    leaderClass = AlignmentClass(GetAlignmentLevelB(&GetRosterLeader()->core));
    characterClass = AlignmentClass(GetAlignmentLevelB(character));
    if (leaderClass + characterClass == 0 && leaderClass != ALIGNMENT_NEUTRAL) {
        return -1;
    }
    return 0;
}

b16 ClearAnalyzed(void) {
    memset(s_analyzed, 0, sizeof(s_analyzed));
    return false;
}

void SetAnalyzed(i16 id, i16 on) {
    if (on == false) {
        ClearBit(s_analyzed, id);
        return;
    }
    SetBit(s_analyzed, id);
}

b16 HasAnalyzeData(i16 id) {
    return TestBit(s_analyzed, id);
}

i16 SaveFamiliarityCounts(FILE* fp) {
    return sizeof(s_familiarityCounts)
           - fwrite(s_familiarityCounts, 1, sizeof(s_familiarityCounts), fp);
}

i16 LoadFamiliarityCounts(FILE* fp) {
    return sizeof(s_familiarityCounts)
           - fread(s_familiarityCounts, 1, sizeof(s_familiarityCounts), fp);
}

i16 SaveAnalyzed(FILE* fp) {
    return sizeof(s_analyzed) - fwrite(s_analyzed, 1, sizeof(s_analyzed), fp);
}

i16 LoadAnalyzed(FILE* fp) {
    ClearAnalyzed();
    return sizeof(s_analyzed) - fread(s_analyzed, 1, sizeof(s_analyzed), fp);
}

void FreeEncounterTables(void) {
    s_fieldTable = FreeHandle(s_fieldTable);
    s_encounterBlock = FreeHandle(s_encounterBlock);
    s_encounterWeights = FreeHandle(s_encounterWeights);
    s_encounterChoices = FreeHandle(s_encounterChoices);
}

void LoadEncounterTables(void) {
    FILE* fp;
    FreeEncounterTables();
    fp = OpenDataFile(DATA_TABLE_WORLD_ENCOUNTERS, DATA_FILE_TABLE, 0);
    s_encounterChoices = ReadRawHandle(fp);
    s_encounterWeights = ReadRawHandle(fp);
    CloseDataFile(fp);
    fp = OpenDataFile(DATA_TABLE_WORLD_FIELD_INDEX, DATA_FILE_TABLE, 0);
    s_fieldTable = ReadRawHandle(fp);
    CloseDataFile(fp);
}

i16 RollWorldMapEncounter(i16 x, i16 y) {
    i16 cell;
    i16 variant;
    WorldEncounterCell* cells;
    CharacterCore* leader = GetRosterCharacter(ROSTER_LEADER);
    if (TestCharacterFlag(leader, ACTOR_FLAG_ESTOMA) == true) {
        return -1;
    }
    if (CheckWorldEncounterInterval() < 1) {
        return -1;
    }
    variant = 0;
    cell = LoadWorldEncounterBlock(x, y);
    cells = HandleReadPtr(s_encounterBlock);
    if (!IsEncounterFlagWordAllowed(&GetWorldEncounterVariant(&cells[cell], variant)->condition)) {
        variant = 1;
        if (!IsEncounterFlagWordAllowed(
                &GetWorldEncounterVariant(&cells[cell], variant)->condition
            )) {
            return 0;
        }
    }
    s_fieldTableIndex = cells[cell].fieldTable;
    if (!TestWorldEncounterChance(GetWorldEncounterVariant(&cells[cell], variant)->chance)) {
        return 0;
    }
    s_encounterCount = PrepareWorldEncounter(
        GetWorldEncounterVariant(&cells[cell], variant)->weights,
        GetWorldEncounterVariant(&cells[cell], variant)->choices,
        GetWorldEncounterVariant(&cells[cell], variant)->maximum
    );
    return s_encounterCount;
}

i16 CheckWorldEncounterInterval(void) {
    u32 next;
    u32 now;
    if (!(g_mousePosition.buttons & MOUSE_RIGHT_DOWN)) {
        next = s_lastEncounterMinute + 120;
    } else {
        next = GetClockMinutes() + 120;
    }
    now = GetClockMinutes();
    if (now < next) {
        return -1;
    }
    s_lastEncounterMinute = now;
    return 1;
}

i16 LoadWorldEncounterBlock(i16 x, i16 y) {
    i16 block = GetWorldMapBlock(x, y);
    FILE* fp;
    s_encounterBlock = FreeHandle(s_encounterBlock);
    fp = OpenDataFile(block + DATA_TABLE_WORLD_ENCOUNTER_BLOCKS_BEGIN, DATA_FILE_TABLE, 0);
    s_encounterBlock = ReadRawHandle(fp);
    CloseDataFile(fp);
    if (IsOddMapLayer()) {
        return WORLD_ENCOUNTER_CELLS;
    }
    x = GetWorldBlockX(x);
    y = GetWorldBlockY(y);
    x /= WORLD_ENCOUNTER_CELL_WIDTH;
    y /= WORLD_ENCOUNTER_CELL_HEIGHT;
    x += y * WORLD_ENCOUNTER_COLUMNS;
    return x;
}

b16 TestWorldEncounterChance(i16 chance) {
    i16 totalChance = chance + s_encounterChanceBonus;
    if (totalChance < RandomAverage(1, 100, 2)) {
        s_encounterChanceBonus++;
        if (RosterContainsId(HUMAN_ASUKA)) {
            s_encounterChanceBonus++;
        }
        return false;
    }
    s_encounterChanceBonus = 0;
    return true;
}

i16 PrepareWorldEncounter(i16 weights, i16 choices, i16 maximum) {
    i16 count;
    i16 i;
    maximum = GetWorldEncounterMaximum(maximum);
    if (maximum == 0) {
        return 0;
    }
    count = RandomAverage(1, maximum, 1);
    s_encounterGroups[0] = s_encounterGroups[1] = PickWorldEncounterGroup(weights, choices);
    for (i = 0; i < 10 && s_encounterGroups[1] == s_encounterGroups[0]; i++) {
        s_encounterGroups[1] = PickWorldEncounterGroup(weights, choices);
    }
    AssignWorldEncounterGroups(count);
    return count;
}

i16 GetWorldEncounterMaximum(i16 maximum) {
    if (RosterContainsId(HUMAN_ASUKA)) {
        maximum += 2;
    }
    maximum += GetPartyEncounterSizeBonus();
    if (maximum >= FIELD_OBJECT_COUNT) {
        maximum = FIELD_OBJECT_COUNT;
    }
    return maximum;
}

i16 GetPartyEncounterSizeBonus(void) {
    i16 total = 0;
    i16 count = 0;
    i16 i;
    CharacterCore* character;
    for (i = 0; i < PARTY_SIZE; i++) {
        character = GetPartyCharacter(i);
        if (character != NULL && IsHumanCharacter(character)) {
            count++;
            total += GetStatTotal(character, STAT_FORTUNE);
        }
    }
    if (count < 1) {
        return 0;
    }
    total = 50 - total / count;
    total /= 10;
    if (total < 1) {
        total = 1;
    }
    return total;
}

i16 PickWorldEncounterGroup(i16 weights, i16 choices) {
    const WorldEncounterWeights* table = HandleReadPtr(s_encounterWeights);
    const WorldEncounterChoices* groups;
    i16 roll = RandomAverage(1, 100, 0);
    i16 total;
    i16 i;
    if (RosterContainsId(HUMAN_ASUKA)) {
        roll += 10;
    }
    total = 0;
    for (i = 0; i < WORLD_ENCOUNTER_GROUPS; i++) {
        const u8* weightRow = table[weights].weights;
        total += weightRow[i];
        if (roll < total) {
            groups = HandleReadPtr(s_encounterChoices);
            return groups[choices].groups[i];
        }
    }
    groups = HandleReadPtr(s_encounterChoices);
    return groups[choices + 1].groups[0];
}

i16 AssignWorldEncounterGroups(i16 count) {
    i16 i;
    for (i = 0; i < count; i++) {
        if (RandomAverage(1, 100, 0) < 40) {
            g_worldEncounterGroupSlots[i] = 1;
        } else {
            g_worldEncounterGroupSlots[i] = 0;
        }
    }
    return count;
}

void LoadFieldTable(void) {
    FILE* fp = NULL;
    EncounterFieldImage* images;
    if (s_fieldTable == 0) {
        fp = OpenDataFile(DATA_TABLE_WORLD_FIELD_INDEX, DATA_FILE_TABLE, 0);
        s_fieldTable = ReadRawHandle(fp);
        CloseDataFile(fp);
    }
    images = HandleReadPtr(s_fieldTable);
    LoadFieldImage(
        images[s_fieldTableIndex].image + 0x5000,
        images[s_fieldTableIndex].variant,
        images[s_fieldTableIndex].option
    );
    if (fp != NULL) {
        s_fieldTable = FreeHandle(s_fieldTable);
    }
}

void PrepareFieldRandom(void) {
    i16 i;
    i16 x;
    i16 y;
    i16 along;
    i16 across;
    i16 spread;
    CharacterCore* actor;
    for (i = 0; i < s_encounterCount; i++) {
        x = g_party.field.pos.x;
        y = g_party.field.pos.y;
        along = RandomAverage(-3, 0, 0);
        spread = s_encounterSpread[-along];
        across = RandomAverage(-spread, spread, 0);
        OffsetMapCoord(&x, &y, g_party.field.pos.direction, across, along);
        SpawnFieldObject(
            g_worldEncounterGroupSlots[i],
            x,
            y,
            OppositeDirection(g_party.field.pos.direction),
            s_encounterGroups[g_worldEncounterGroupSlots[i]],
            false,
            FIELD_OBJECT_NO_EVENT,
            false
        );
        actor = GetFieldActorCore(GetFieldActor(i));
        AlertActor(actor, ATTITUDE_VERY_HOSTILE);
    }
    LoadEnemyGroupSlot(FIELD_LAYER_FIRST, s_encounterGroups[FIELD_LAYER_FIRST]);
    LoadEnemyGroupSlot(FIELD_LAYER_SECOND, s_encounterGroups[FIELD_LAYER_SECOND]);
}

b32 AnyObjectInReach(void) {
    b32 found = false;
    i16 i;
    i16 object;
    for (i = 0; i < FIELD_OBJECT_COUNT; i++) {
        object = GetLiveObject(i);
        if (object >= 0 && HasObjectInReach(REACH_SHARED_PARTY_CELL, -1, object)) {
            found = true;
        }
    }
    return found;
}
