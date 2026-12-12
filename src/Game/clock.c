#include <rva.h>

#include <File/DataFile.h>
#include <File/DataFileKind.h>
#include <File/DataTableId.h>
#include <Game/ActorFlag.h>
#include <Game/AreaLevel.h>
#include <Game/AreaMap.h>
#include <Game/AreaNpc.h>
#include <Game/Automap.h>
#include <Game/AutomapData.h>
#include <Game/Character.h>
#include <Game/Clock.h>
#include <Game/Field.h>
#include <Game/FieldHud.h>
#include <Game/FieldMain.h>
#include <Game/FieldMap.h>
#include <Game/FieldObject.h>
#include <Game/FieldSight.h>
#include <Game/FieldSupport.h>
#include <Game/FieldView.h>
#include <Game/GameState.h>
#include <Game/MapArea.h>
#include <Game/ObjectRecord.h>
#include <Game/Scene.h>
#include <Game/SkillUse.h>
#include <Game/SpecialItems.h>
#include <Game/WorldMap.h>
#include <Gfx/ImageHandle.h>
#include <Gfx/VramAccess.h>
#include <Input/Mouse.h>
#include <Mem/Alloc.h>
#include <Mem/Handle.h>
#include <Script/EventFlags.h>
#include <Script/ScenarioFlag.h>
#include <Script/ScriptVars.h>
#include <Sound/Sound.h>
#include <Ui/Panel.h>
#include <Util/BitSet.h>
#include <Util/Range.h>

#include <stddef.h>
#include <stdio.h>
#include <string.h>

static CellKind s_cellKinds[] = {
    {CELL_STAIRS_UP, CELL_EVENT_STAIRS, 0, 0},
    {CELL_STAIRS_DOWN, CELL_EVENT_STAIRS, 0, 0},
    {CELL_STEPS_UP, CELL_EVENT_STAIRS, 0, 0},
    {CELL_STEPS_DOWN, CELL_EVENT_STAIRS, 0, 0},
    {CELL_FORCED_MOVE_NORTH, CELL_EVENT_FORCED_MOVE, 0, 0},
    {CELL_FORCED_MOVE_EAST, CELL_EVENT_FORCED_MOVE, 0, 0},
    {CELL_FORCED_MOVE_SOUTH, CELL_EVENT_FORCED_MOVE, 0, 0},
    {CELL_FORCED_MOVE_WEST, CELL_EVENT_FORCED_MOVE, 0, 0},
    {CELL_SPIN_RIGHT, CELL_EVENT_FORCED_MOVE, 0, 0},
    {CELL_SPIN_AROUND, CELL_EVENT_FORCED_MOVE, 0, 0},
    {CELL_SPIN_LEFT, CELL_EVENT_FORCED_MOVE, 0, 0},
    {CELL_FORCED_MOVE_BACK, CELL_EVENT_FORCED_MOVE, 0, 0},
    {CELL_MARKED_WARP, CELL_EVENT_MARKED_WARP, 0, 0},
    {CELL_EXIT, CELL_EVENT_WORLD_EXIT, 0, 0},
    {CELL_FROZEN_SCENE, CELL_EVENT_FROZEN_SCENE, CELL_KIND_CHECK_FACING, 0},
    {CELL_FACING_SCRIPT, CELL_EVENT_SCRIPT, CELL_KIND_CHECK_FACING, 0},
    {CELL_UNUSED_FLOOR_PROPERTY, CELL_EVENT_FLOOR_PROPERTY, 0, 0},
    {0x8b, CELL_EVENT_FLOOR_PROPERTY, 0, 0},
    {0x8c, CELL_EVENT_FLOOR_PROPERTY, 0, 0},
    {CELL_DARK, CELL_EVENT_FLOOR_PROPERTY, 0, 0},
    {CELL_COMMAND_BLOCKED, CELL_EVENT_FLOOR_PROPERTY, 0, 0},
    {0x8f, CELL_EVENT_FLOOR_PROPERTY, 0, 0},
    {CELL_CHUTE, CELL_EVENT_CHUTE, 0, 0},
    {CELL_TREASURE_BOX_FIRST_FRAME_PAIR, CELL_EVENT_FADE_SCENE, 0, 0},
    {CELL_TREASURE_BOX_SECOND_FRAME_PAIR, CELL_EVENT_FADE_SCENE, 0, 0},
    {CELL_INERT, CELL_EVENT_INERT, 0, 0},
    {CELL_CODE_TABLE_END, CELL_EVENT_NONE, 0, 0},
};

static i16 s_kindFirstRow[] = {-1, 18, -1, 14, 16, 6,  -1, -1, -1, 4,  16, -1, -1, -1,
                               -1, -1, -1, -1, -1, 24, -1, -1, -1, -1, -1, 8,  12, -1,
                               2,  -1, 0,  20, -1, 10, -1, -1, -1, 0,  0,  0};

static i16 s_imageFirstRow[] = {30, 63, -1, 32, 50, -1, 35, 47, 80, -1, -1, -1, -1, -1, 39, 43};

static i16 s_panelImage = -1;

static i16 s_currentLevel = -1;

static u8 s_areaRecord[0x2800] = {0};

static i16 s_preserveAreaFlags = 0;

static i16 s_preserveLevelFlags = 0;

static b16 s_turnElapsed = false;

static i16 s_roundTicks = 0;

static i32 s_moonFlags = 0;

AreaMap* g_areaMap = NULL;

AreaLevel* g_areaLevel = NULL;

static char s_noAreaName[4] = "";

i16 g_tickElapsed;

GameClock g_clock;

void InitClock(void) {
    g_clock.frames = 1;
    g_clock.framesPerTick = 5;
    g_clock.minuteStep = 2;
    g_clock.minuteAcc = 0;
    g_clock.minuteLimit = 60;
    g_clock.days = 0;
    g_clock.moonTicks = 0;
    ResetClockPhaseAndTime(&g_clock);
    g_tickElapsed = 0;
    if (!s_moonFlags) {
        FILE* fp = OpenDataFile(DATA_TABLE_MOON_FLAGS, DATA_FILE_TABLE, 0);
        s_moonFlags = ReadRawHandle(fp);
        CloseDataFile(fp);
    }
}

i16 AdvanceClock(u16 minutes) {
    i16 changed = TickClock(minutes);
    ModifyEventFlag(
        EVENT_FLAG_BANK_SCENARIO,
        SCENARIO_FULL_MOON_1,
        g_clock.moonPhase != MOON_PHASE_FULL
    );
    ModifyEventFlag(
        EVENT_FLAG_BANK_SCENARIO,
        SCENARIO_NEW_MOON_1,
        g_clock.moonPhase != MOON_PHASE_NEW
    );
    ApplyClockChanges(changed);
    DrawDownCountdown(minutes);
    ExpireSpecialItems();
    TickPartyTimers(minutes);
    return changed;
}

i16 TickClock(u16 minutes) {
    i16 changed = CLOCK_UPDATE_TICK | CLOCK_UPDATE_MINUTE;
    u16 total = minutes + g_clock.minute;
    u16 carry = total / 60;
    g_clock.minute = total % 60;
    if (carry) {
        changed = CLOCK_UPDATE_TICK | CLOCK_UPDATE_MINUTE | CLOCK_UPDATE_HOUR;
    }
    total = carry + g_clock.hour;
    carry = total / 24;
    g_clock.hour = total % 24;
    if (carry) {
        changed |= CLOCK_UPDATE_DAY;
    }
    g_clock.days += carry;
    total = g_clock.moonTicks;
    total = total + minutes;
    carry = total / MOON_PHASE_TICKS;
    g_clock.moonTicks = total % MOON_PHASE_TICKS;
    if (carry) {
        changed |= CLOCK_UPDATE_MOON;
    }
    total = carry + g_clock.moonPhase;
    g_clock.moonPhase = total % MOON_PHASE_COUNT;
    return changed;
}

void ApplyClockChanges(i16 changed) {
    i16 i;
    u8* flags;
    CharacterCore* character;
    if (!(changed & CLOCK_UPDATE_MOON)) {
        return;
    }
    ModifyEventFlag(EVENT_FLAG_BANK_ITEM_EFFECTS, ITEM_EFFECT_CORE_SHIELD, BIT_CHANGE_CLEAR);
    flags = GetCharacterFlags(GetRosterCharacter(ROSTER_LEADER));
    ClearBit(flags, ACTOR_FLAG_ESTOMA);
    for (i = 0; i < FIELD_OBJECT_COUNT; i++) {
        i16 object = GetLiveObject(i);
        if (object >= 0) {
            flags = GetCharacterFlags(GetCombatant(object));
            SetBit(flags, ACTOR_FLAG_NOTICED);
        }
    }
    for (i = 0; i < PARTY_SIZE; i++) {
        character = GetPartyCharacter(i);
        if (ApplyMoonPhase(character, g_clock.moonPhase)) {
            RecalcCharacterStats(character);
        }
    }
    for (i = 0; i < FIELD_OBJECT_COUNT; i++) {
        i16 object = GetLiveObject(i);
        if (object >= 0) {
            character = GetCombatant(object);
            if (ApplyMoonPhase(character, g_clock.moonPhase)) {
                RecalcCharacterStats(character);
            }
        }
    }
    if (g_clock.moonPhase == MOON_PHASE_FULL) {
        ModifyEventFlag(EVENT_FLAG_BANK_SCENARIO, SCENARIO_FULL_MOON_2, BIT_CHANGE_CLEAR);
    }
    if (g_clock.moonPhase == MOON_PHASE_NEW) {
        ModifyEventFlag(EVENT_FLAG_BANK_SCENARIO, SCENARIO_NEW_MOON_2, BIT_CHANGE_CLEAR);
    }
    if (g_clock.moonPhase == MOON_PHASE_FULL) {
        ModifyEventFlag(
            EVENT_FLAG_BANK_ITEM_EFFECTS,
            ITEM_EFFECT_KUSHINADA_JAR_USED,
            BIT_CHANGE_CLEAR
        );
        ModifyEventFlag(EVENT_FLAG_BANK_ITEM_EFFECTS, ITEM_EFFECT_SOMA_CUP_USED, BIT_CHANGE_CLEAR);
    }
    if (g_clock.moonPhase == MOON_PHASE_AFTER_FULL) {
        ClearMoonFlags();
    }
}

void ClearMoonFlags(void) {
    u8* list;
    i16 i;
    if (!s_moonFlags) {
        return;
    }
    list = HandleReadPtr(s_moonFlags);
    for (i = 0; list[i] != 0xff; i += 2) {
        ModifyEventFlag(list[i], list[i + 1], BIT_CHANGE_CLEAR);
    }
}

i16 TickGameClock(i16 paused) {
    s_turnElapsed = false;
    if (--g_clock.frames != 0) {
        return CLOCK_UPDATE_NONE;
    }
    g_clock.frames = g_clock.framesPerTick;
    if (++s_roundTicks >= 24) {
        s_roundTicks = 0;
        s_turnElapsed = true;
    }
    if (paused) {
        return CLOCK_UPDATE_TICK;
    }
    g_clock.minuteAcc += g_clock.minuteStep;
    if (g_clock.minuteAcc < g_clock.minuteLimit) {
        return CLOCK_UPDATE_TICK;
    }
    g_clock.minuteAcc -= g_clock.minuteLimit;
    return AdvanceClock(1);
}

i16 HasTurnElapsed(void) {
    return s_turnElapsed;
}

i16 SaveClock(FILE* fp) {
    return 1 - fwrite(&g_clock, sizeof(g_clock), 1, fp);
}

i16 LoadClock(FILE* fp) {
    GameClock clock;
    i16 errors = 1 - fread(&clock, sizeof(clock), 1, fp);
    g_clock.days = clock.days;
    g_clock.moonTicks = clock.moonTicks;
    g_clock.moonPhase = clock.moonPhase;
    g_clock.hour = clock.hour;
    g_clock.minute = clock.minute;
    return errors;
}

void SetAreaFlagPreservation(i16 preserveAreaFlags, i16 preserveLevelFlags) {
    if (preserveAreaFlags != FLAG_PRESERVATION_KEEP) {
        s_preserveAreaFlags = preserveAreaFlags;
    }
    if (preserveLevelFlags != FLAG_PRESERVATION_KEEP) {
        s_preserveLevelFlags = preserveLevelFlags;
    }
}

void UnloadAreaMap(void) {
    StoreAutomapLevel();
    if (g_areaMap) {
        g_areaMap->area = -1;
    }
    g_areaLevel = NULL;
}

void SpawnMapObjects(i16 cellCode) {
    u8 special = 0;
    i16 index = 0;
    MapSpawn* entry;
    i16 layer;
    i16 object;
    SetSpawnInterval(GetCellSpawnRate(cellCode));
    if (TestLevelEvent(g_party.field.pos.level) == true) {
        return;
    }
    if (!g_areaLevel) {
        return;
    }
    if (g_party.field.pos.area == MAP_AREA_HARAJUKU && g_party.field.pos.level == 6) {
        special = 1;
    } else if (g_party.field.pos.area == MAP_AREA_SHANSHAN_CITY && g_party.field.pos.level == 4) {
        special = 2;
    }
    for (entry = g_areaLevel->spawns; entry->xLayer != 0xff; entry++, index++) {
        if (special == 1 && GetMapSpawnX(entry) == 4 && entry->y == 0) {
            continue;
        }
        if (special == 2 && GetMapSpawnX(entry) == 9 && entry->y == special) {
            entry->y = 1;
        }
        if (!IsSpawnEnabled(entry)) {
            RaiseObjectEvent(index, 0);
            continue;
        }
        if (!RaiseObjectEvent(index, 1)) {
            continue;
        }
        if (GetMapCellCode(GetMapSpawnX(entry), entry->y) != cellCode) {
            continue;
        }
        layer = GetMapSpawnLayer(entry);
        object =
            SpawnMapObject(layer, GetMapSpawnX(entry), entry->y, RandomAverage(0, 3, 0), index);
        SetObjectEventFlag(object, entry->flagBank, entry->flagIndex);
    }
}

i16 IsSpawnEnabled(MapSpawn* entry) {
    u8 bank = entry->flagBank;
    u8 index = entry->flagIndex;
    u8 result;
    if (bank == 0xff && index == bank) {
        return 1;
    }
    result = IsEventFlagSet(bank, index) ? 0x80 : 0;
    result = ~result;
    result ^= bank;
    result >>= 7;
    return result;
}

i16 BuildRoomMap(i16 detectChanges) {
    if (!g_areaLevel) {
        return 0;
    }
    if (detectChanges) {
        return RoomRegionsChanged(
            g_areaLevel->roomWalls,
            g_areaLevel->roomDoors,
            g_areaLevel->width,
            g_areaLevel->height
        );
    }
    MarkRoomRegions(
        g_areaLevel->roomWalls,
        g_areaLevel->roomDoors,
        g_areaLevel->width,
        g_areaLevel->height
    );
    return 0;
}

void SpawnLevelObjects(void) {
    ObjectCell* cell;
    if (!g_areaLevel) {
        return;
    }
    ClearAreaNpcs();
    for (cell = g_areaLevel->objects; !IsCellListEnd(&cell->head); cell++) {
        if (!IsCellFlagSet(cell, 3) && IsReservedObjectCell(&cell->head)
            && !IsObjectCell(GetMapCellCode(cell->head.x, cell->head.y))) {
            AddAreaNpc((u8*)cell);
        }
    }
}

void RespawnAreaActors(void) {
    ResetFieldObjects();
    ResetFieldScene();
    BuildRoomMap(0);
    SpawnMapObjects(GetPartyCellCode());
    SpawnLevelObjects();
    UpdateCurrentRoom();
    SetRoomRebuildRequest(false);
}

void SelectAreaLevel(i16 level, i16 force) {
    if (level >= g_areaMap->levelCount) {
        level = 0;
    }
    if (force || level != s_currentLevel) {
        ResetFieldMemory();
        g_areaLevel = AreaLevelAt(g_areaMap, level);
        if (!s_preserveLevelFlags) {
            SetFlagBank(EVENT_FLAG_BANK_LEVEL);
            ClearFlagBank(EVENT_FLAG_BANK_LEVEL_SCRATCH);
        }
        s_preserveLevelFlags = 0;
        ResetFieldObjects();
        ResetFieldScene();
        if (g_areaLevel->wallSet != WALL_TEXTURE_KEEP_CURRENT) {
            LoadRoomWallTexture(g_areaLevel->wallSet, g_areaLevel->wallVariant);
        }
        RespawnAreaActors();
    }
    g_party.field.pos.x = WrapMapCoord(g_party.field.pos.x, g_areaLevel->width);
    g_party.field.pos.y = WrapMapCoord(g_party.field.pos.y, g_areaLevel->height);
    PlayLevelMusic();
    s_currentLevel = level;
    AllocAutomapLevels();
    StoreAutomapLevel();
    LoadAutomapLevel(g_areaMap->area, level);
    RebuildViewScene();
}

void LoadAreaMap(i16 area, i16 level) {
    i16 force = 0;
    if (!g_areaMap || g_areaMap->area != area) {
        FILE* fp;
        if (!g_areaMap) {
            g_areaMap = AllocCleared(1, 0x2c00);
        }
        if (!s_preserveAreaFlags) {
            SetFlagBank(EVENT_FLAG_BANK_AREA);
        }
        s_preserveAreaFlags = 0;
        SetFlagBank(EVENT_FLAG_BANK_SCRATCH);
        UnloadAreaMap();
        fp = OpenDataFile(area, DATA_FILE_MAP, 0);
        ReadCryptRecord(fp, s_areaRecord);
        CloseDataFile(fp);
        DecodeAreaMap(g_areaMap, s_areaRecord);
        g_areaMap->area = area;
        if (area == MAP_AREA_SHINJUKU_TOCHO) {
            AreaLevelAt(g_areaMap, 1)->floor = -1;
        }
        ResetLevelEvents();
        force = true;
    }
    SelectAreaLevel(level, force);
}

void DecodeAreaMap(AreaMap* map, u8* record) {
    const AreaRecord* head = (const AreaRecord*)record;
    u16 headerGrowth;
    i16 i;
    map->name = (char*)record + head->nameOffset;
    map->levelCount = head->levelCount;
    headerGrowth = (map->levelCount + 1) * sizeof(u16);
    for (i = 0; i < map->levelCount; i++) {
        const u16* offsets = head->levelOffsets + i;
        const AreaLevelRecord* src = (const AreaLevelRecord*)(record + offsets[0]);
        AreaLevel* level;
        u8* base;
        level = map->levels[i] =
            (AreaLevel*)((u8*)map + i * (sizeof(AreaLevel) - sizeof(AreaLevelRecord)) + headerGrowth
                         + offsets[0]);
        base = (u8*)map + (i + 1) * (sizeof(AreaLevel) - sizeof(AreaLevelRecord)) + headerGrowth;
        level->blockBits = base + src->blockBitsOffset;
        level->walls = (u16*)(base + src->wallsOffset);
        level->warps = (WarpCell*)(base + src->warpsOffset);
        level->battles = (BattleCell*)(base + src->battlesOffset);
        level->links = (LinkCell*)(base + src->linksOffset);
        level->objects = (ObjectCell*)(base + src->objectsOffset);
        level->spawns = (MapSpawn*)(base + src->spawnsOffset);
        level->scripts = (ScriptCell*)(base + src->scriptsOffset);
        level->doors = base + src->doorsOffset;
        level->exits = (ExitCell*)(base + src->exitsOffset);
        level->boxes = (TreasureBox*)(base + src->boxesOffset);
        level->roomDoors = base + src->roomDoorsOffset;
        level->roomWalls = base + src->roomWallsOffset;
        level->width = src->width;
        level->height = src->height;
        level->revealFlagBank = src->revealFlagBank;
        level->revealFlagIndex = src->revealFlagIndex;
        level->floor = src->floor;
        level->wallSet = src->wallSet;
        level->wallVariant = src->wallVariant;
        level->byte3e = src->byte24;
        level->byte3f = src->byte25;
        level->music = src->music;
        level->defaultMusic = src->defaultMusic;
        level->roomBits = base + src->roomBitsOffset;
        if (i < map->levelCount - 1) {
            size_t span = offsets[1] - offsets[0];
            memcpy(level + 1, src + 1, span);
        } else {
            memcpy(level + 1, src + 1, sizeof s_areaRecord - offsets[0]);
        }
    }
}

void PlayLevelMusic(void) {
    i16 i;
    if (!g_areaLevel) {
        return;
    }
    for (i = 0; i < 5; i++) {
        if (!IsEventFlagSet(
                g_areaLevel->music.choices[i].flagBank,
                g_areaLevel->music.choices[i].flagIndex
            )) {
            PlayMusic(g_areaLevel->music.choices[i].music, true);
            return;
        }
    }
    PlayMusic(g_areaLevel->defaultMusic, true);
}

i16 GetCurrentArea(void) {
    return g_areaMap->area;
}

i16 GetAreaLevelCount(void) {
    return g_areaMap->levelCount;
}

MapCoord GetAreaSize(i16 level) {
    MapCoord size;
    size.x = AreaLevelAt(g_areaMap, level)->width;
    size.y = AreaLevelAt(g_areaMap, level)->height;
    return size;
}

char* GetAreaName(void) {
    if (!g_areaMap) {
        return s_noAreaName;
    }
    return g_areaMap->name;
}

i16 GetLevelFloor(void) {
    if (!g_areaLevel) {
        return 0;
    }
    return g_areaLevel->floor;
}

void GetMapSize(i16* width, i16* height) {
    if (!g_areaLevel) {
        *height = 0;
        *width = 0;
        return;
    }
    *width = g_areaLevel->width;
    *height = g_areaLevel->height;
}

u16* GetWallMap(void) {
    if (!g_areaLevel) {
        return NULL;
    }
    return g_areaLevel->walls;
}

b16 IsCellAt(i16 x, i16 y, const CellHead* cell) {
    if (x == cell->x && y == cell->y) {
        return true;
    }
    return false;
}

b16 IsCellFlagSet(const void* record, i16 offset) {
    const u8* bytes = record;

    if (bytes[offset] == 0 && bytes[offset + 1] == 0) {
        return false;
    }
    return IsEventFlagSet(bytes[offset], bytes[offset + 1]);
}

const CellKind* FindCellKind(const CellHead* cell) {
    const CellKind* kind;

    for (kind = s_cellKinds; kind->code != CELL_CODE_TABLE_END; kind++) {
        if (kind->code == cell->code) {
            return kind;
        }
    }
    return NULL;
}

i16 CheckCellEvent(i16 x, i16 y, i16 level) {
    WarpCell* warp;
    BattleCell* battle;
    LinkCell* link;
    ObjectCell* object;
    ExitCell* exit;
    TreasureBox* box;
    ScriptCell* script;
    const CellKind* kind;
    i16 layer;

    for (warp = AreaLevelAt(g_areaMap, level)->warps; !IsCellListEnd(&warp->head); warp++) {
        if (IsCellAt(x, y, &warp->head) && !IsCellFlagSet(warp, 6)) {
            LatchCellDestination(&warp->head, 3, 4, CELL_FIELD_NONE, 5, 8);
            SetSceneCell(&warp->head);
            kind = FindCellKind(&warp->head);
            if (kind == NULL) {
                return CELL_EVENT_WARP;
            }
            return kind->kind;
        }
    }

    for (battle = AreaLevelAt(g_areaMap, level)->battles; !IsCellListEnd(&battle->head); battle++) {
        if (IsCellAt(x, y, &battle->head) && !IsCellFlagSet(battle, 3)
            && !IsCellFlagSet(battle, 7)) {
            SetFieldPair(battle->battleFlag[0], battle->battleFlag[1]);
            LatchCellDestination(
                &battle->head,
                5,
                6,
                CELL_FIELD_NONE,
                CELL_FIELD_NONE,
                CELL_FIELD_NONE
            );
            SetSceneCell(&battle->head);
            return CELL_EVENT_BATTLE;
        }
    }

    for (link = AreaLevelAt(g_areaMap, level)->links; !IsCellListEnd(&link->head); link++) {
        if (!IsCellAt(x, y, &link->head) || IsCellFlagSet(link, 3)) {
            continue;
        }
        LatchCellDestination(&link->head, 5, 6, 7, CELL_FIELD_NONE, CELL_FIELD_NONE);
        SetSceneCell(&link->head);
        SetCellScript(OffsetByWord((u8*)g_areaMap, &link->script));
        kind = FindCellKind(&link->head);
        if (kind == NULL) {
            return CELL_EVENT_SCRIPT;
        }
        if (kind->kind == CELL_EVENT_WORLD_EXIT) {
            layer = link->facings;
            if (layer == 0xff) {
                return CELL_EVENT_SCRIPT;
            }
            SetWorldMapSpot(layer, link->spotX, link->spotY);
            g_worldMapRequest = WORLD_MAP_REQUEST_SAVED_SPOT;
            return kind->kind;
        }
        if ((kind->flags & CELL_KIND_CHECK_FACING) && link->facings != 0
            && !(link->facings & GetFacingBit())) {
            continue;
        }
        if (kind->code == CELL_FROZEN_SCENE) {
            SetSceneScriptFromCell(SCENE_CELL_EVENT_SCRIPT_OFFSET, SCENE_CELL_EVENT_ENTRY_OFFSET);
        }
        return kind->kind;
    }

    for (object = AreaLevelAt(g_areaMap, level)->objects; !IsCellListEnd(&object->head); object++) {
        if (IsReservedObjectCell(&object->head)) {
            continue;
        }
        if (!IsCellAt(x, y, &object->head) || IsCellFlagSet(object, 3)) {
            continue;
        }
        LatchCellDestination(&object->head, 5, 6, 7, CELL_FIELD_NONE, CELL_FIELD_NONE);
        SetSceneCell(&object->head);
        kind = FindCellKind(&object->head);
        if (kind == NULL) {
            return CELL_EVENT_OBJECT;
        }
        if (kind->kind == CELL_EVENT_OBJECT) {
            return kind->kind;
        }
    }

    for (exit = AreaLevelAt(g_areaMap, level)->exits; !IsCellListEnd(&exit->head); exit++) {
        if (!IsCellAt(x, y, &exit->head)) {
            continue;
        }
        LatchCellDestination(&exit->head, 3, 4, 5, CELL_FIELD_NONE, CELL_FIELD_NONE);
        SetSceneCell(&exit->head);
        kind = FindCellKind(&exit->head);
        if (kind == NULL) {
            if (IsCellFlagSet(exit, 3)) {
                continue;
            }
            return CELL_EVENT_TRAP;
        }
        if (kind->kind != CELL_EVENT_CHUTE) {
            return kind->kind;
        }
        if (IsCellFlagSet(exit, 6)) {
            continue;
        }
        LatchCellDestination(&exit->head, 3, 4, CELL_FIELD_NONE, 5, CELL_FIELD_NONE);
        g_cellDestArea = g_areaMap->area;
        return kind->kind;
    }

    for (box = AreaLevelAt(g_areaMap, level)->boxes; !IsCellListEnd(&box->head); box++) {
        if (!IsCellAt(x, y, &box->head)) {
            continue;
        }
        kind = FindCellKind(&box->head);
        if (kind == NULL) {
            continue;
        }
        LatchCellDestination(&box->head, 5, 6, 7, CELL_FIELD_NONE, CELL_FIELD_NONE);
        SetSceneCell(&box->head);
        SetCellScript(NULL);
        return kind->kind;
    }

    for (script = AreaLevelAt(g_areaMap, level)->scripts; !IsCellListEnd(&script->head); script++) {
        if (!IsCellAt(x, y, &script->head) || IsCellFlagSet(script, 3)) {
            continue;
        }
        LatchCellDestination(&script->head, 5, 6, 7, CELL_FIELD_NONE, CELL_FIELD_NONE);
        SetSceneCell(&script->head);
        SetCellScript(OffsetByWord((u8*)g_areaMap, &script->script));
        SwapSceneCellParams();
        kind = FindCellKind(&script->head);
        if (kind == NULL) {
            return CELL_EVENT_SCRIPT;
        }
        return kind->kind;
    }
    return CELL_EVENT_NONE;
}

void LatchCellDestination(const CellHead* cell, i16 x, i16 y, i16 direction, i16 level, i16 area) {
    const u8* bytes = &cell->x;
    g_cellX = cell->x;
    g_cellY = cell->y;
    g_cellCode = cell->code;
    g_cellDestX = bytes[x];
    g_cellDestY = bytes[y];
    if (direction != CELL_FIELD_NONE) {
        g_cellDestDirection = bytes[direction];
    }
    if (level != CELL_FIELD_NONE) {
        g_cellDestLevel = bytes[level];
    }
    if (area != CELL_FIELD_NONE) {
        g_cellDestArea = bytes[area];
    }
}

b16 IsDarkCell(i16 x, i16 y) {
    ObjectCell* cell;
    if (g_areaLevel == NULL) {
        return true;
    }
    for (cell = g_areaLevel->objects; !IsCellListEnd(&cell->head); cell++) {
        if (IsCellAt(x, y, &cell->head) && !IsCellFlagSet(cell, 3)
            && cell->head.code == CELL_DARK) {
            return true;
        }
    }
    return false;
}

b16 IsCellCommandBlocked(i16 x, i16 y) {
    ObjectCell* cell;
    if (g_areaLevel == NULL) {
        return true;
    }
    for (cell = g_areaLevel->objects; !IsCellListEnd(&cell->head); cell++) {
        if (IsCellAt(x, y, &cell->head) && !IsCellFlagSet(cell, 3)
            && cell->head.code == CELL_COMMAND_BLOCKED) {
            return true;
        }
    }
    return false;
}

b16 IsRoomCell(i16 x, i16 y) {
    if (g_areaLevel == NULL) {
        return false;
    }
    return TestBit(g_areaLevel->roomBits, g_areaLevel->width * y + x);
}

i16 IsCellBlocked(i16 level, i16 mode, i16 x, i16 y) {
    WarpCell* warp;
    BattleCell* battle;
    LinkCell* link;
    ScriptCell* script;
    ExitCell* exit;
    TreasureBox* box;
    i16 hit;
    i16 index;
    for (warp = AreaLevelAt(g_areaMap, level)->warps; !IsCellListEnd(&warp->head); warp++) {
        if ((hit = CheckBlockingCell(&warp->head, mode, 6, x, y)) > 0) {
            return hit;
        }
    }
    for (battle = AreaLevelAt(g_areaMap, level)->battles; !IsCellListEnd(&battle->head); battle++) {
        if ((hit = CheckBlockingCell(&battle->head, mode, 3, x, y)) > 0) {
            return hit;
        }
    }
    for (link = AreaLevelAt(g_areaMap, level)->links; !IsCellListEnd(&link->head); link++) {
        if ((hit = CheckBlockingCell(&link->head, mode, 3, x, y)) > 0) {
            return hit;
        }
    }
    for (script = AreaLevelAt(g_areaMap, level)->scripts; !IsCellListEnd(&script->head); script++) {
        if ((hit = CheckBlockingCell(&script->head, mode, 3, x, y)) > 0) {
            return hit;
        }
    }
    for (exit = AreaLevelAt(g_areaMap, level)->exits; !IsCellListEnd(&exit->head); exit++) {
        if (exit->head.code == CELL_CHUTE) {
            if ((hit = CheckBlockingCell(&exit->head, mode, 6, x, y)) > 0) {
                return hit;
            }
        } else {
            if ((hit = CheckBlockingCell(&exit->head, mode, 3, x, y)) > 0) {
                return hit;
            }
        }
    }
    for (box = AreaLevelAt(g_areaMap, level)->boxes; !IsCellListEnd(&box->head); box++) {
        if ((hit = CheckBlockingCell(&box->head, mode, 0xb, x, y)) > 0) {
            return hit;
        }
    }
    if (mode == CELL_SCAN_DRAW_ICONS) {
        return 0;
    }
    y = AreaLevelAt(g_areaMap, level)->width * y + x;
    if (TestBit(AreaLevelAt(g_areaMap, level)->blockBits, y)) {
        return 1;
    }
    return TestBit(AreaLevelAt(g_areaMap, level)->roomBits, y);
}

i16 CheckBlockingCell(const CellHead* cell, i16 mode, i16 flagOffset, i16 x, i16 y) {
    if (mode != CELL_SCAN_DRAW_ICONS) {
        return !((y - cell->y) | (x - cell->x));
    }
    if (!IsCellFlagSet(cell, flagOffset)) {
        DrawAutomapCellIcon(cell->code, cell->x, cell->y);
    }
    return -1;
}

i16 GetEventCellCode(i16 x, i16 y) {
    WarpCell* warp;
    LinkCell* link;
    ScriptCell* script;
    if (g_areaLevel == NULL) {
        return CELL_NONE;
    }
    for (warp = g_areaLevel->warps; !IsCellListEnd(&warp->head); warp++) {
        if (IsCellAt(x, y, &warp->head) && !IsCellFlagSet(warp, 6)) {
            return warp->head.code;
        }
    }
    for (link = g_areaLevel->links; !IsCellListEnd(&link->head); link++) {
        if (IsCellAt(x, y, &link->head) && !IsCellFlagSet(link, 3)) {
            return link->head.code;
        }
    }
    for (script = g_areaLevel->scripts; !IsCellListEnd(&script->head); script++) {
        if (IsCellAt(x, y, &script->head) && !IsCellFlagSet(script, 3)) {
            return script->head.code;
        }
    }
    return CELL_NONE;
}

i16 IsStepBarred(i16 x, i16 y, i16 direction, i16 turn) {
    i16 facing;
    DoorCell* door;
    if (g_areaLevel == NULL) {
        return 0;
    }
    facing = TurnDirection(direction, turn);
    for (door = g_areaLevel->doors; !IsCellListEnd(&door->head); door++) {
        if ((door->head.code & 0xf) != WALL_KIND_UNBARRED_DOOR && (door->head.code >> 4) == facing
            && IsCellAt(x, y, &door->head) && !IsCellFlagSet(door, 3)) {
            return door->head.code;
        }
    }
    return 0;
}

i16 WrapMapCoord(i16 value, i16 size) {
    while (value >= size) {
        value -= size;
    }
    while (value < 0) {
        value += size;
    }
    return value;
}

i16 ClampMapCoord(i16 value, i16 size) {
    if (value >= size) {
        value--;
    }
    if (value < 0) {
        value = 0;
    }
    return value;
}

i16 RevealAreaMapAt(i16 x, i16 y) {
    i16 height;
    i16 width;
    if (g_areaLevel == NULL) {
        return 0;
    }
    height = g_areaLevel->height;
    width = g_areaLevel->width;
    x = WrapMapCoord(x, width);
    y = WrapMapCoord(y, height);
    return g_areaLevel->walls[y * width + x];
}

void WrapMapPosition(i16* x, i16* y) {
    if (g_areaLevel == NULL) {
        *y = 0;
        *x = 0;
        return;
    }
    *x = WrapMapCoord(*x, g_areaLevel->width);
    *y = WrapMapCoord(*y, g_areaLevel->height);
}

void ClampMapPosition(i16* x, i16* y) {
    if (g_areaLevel == NULL) {
        *y = 0;
        *x = 0;
        return;
    }
    *x = ClampMapCoord(*x, g_areaLevel->width);
    *y = ClampMapCoord(*y, g_areaLevel->height);
}

#define ReturnWarpCodeAt(firstWarp, mapX, mapY, codeFlags)                                         \
    do {                                                                                           \
        const WarpCell* warp;                                                                      \
        for (warp = (firstWarp); !IsCellListEnd(&warp->head); warp++) {                            \
            if ((mapX) == warp->head.x && (mapY) == warp->head.y) {                                \
                return warp->head.code | (codeFlags);                                              \
            }                                                                                      \
        }                                                                                          \
    } while (0)

i16 GetWarpCodeAtOffset(i16 dx, i16 dy) {
    if (g_areaLevel == NULL) {
        return 0;
    }
    dx += g_party.field.pos.x;
    dy += g_party.field.pos.y;
    ReturnWarpCodeAt(g_areaLevel->warps, dx, dy, 0);
    return 0;
}

i16 GetCellAtOffset(i16 dx, i16 dy) {
    const AreaLevel* level = g_areaLevel;
    const MapPosition* position;
    i16 x;
    i16 y;
    if (level == NULL) {
        return 0;
    }
    position = &g_party.field.pos;
    if (position->x == 2 && position->y == 5 && position->area == MAP_AREA_SHINJUKU_TOCHO
        && position->level == 6 && dx == -1 && dy == 0) {
        return CELL_STAIRS_UP;
    }
    ReturnWarpCodeAt(level->warps, position->x, position->y, CELL_STAIRS_NEAR);
    x = dx + position->x;
    y = dy + position->y;
    ReturnWarpCodeAt(level->warps, x, y, 0);
    return 0;
}

u8* GetLevelList(i16 which) {
    AreaLevel* level = g_areaLevel;
    u8* list;
    if (level == NULL) {
        return NULL;
    }
    list = level->roomWalls;
    if (which) {
        list = level->roomDoors;
    }
    return list;
}

TreasureBox* FindTreasureBoxAt(i16 x, i16 y, i16 select) {
    TreasureBox* box;
    if (g_areaLevel == NULL) {
        return NULL;
    }
    for (box = g_areaLevel->boxes; !IsCellListEnd(&box->head); box++) {
        if (IsCellAt(x, y, &box->head)) {
            if (select) {
                SetSceneCell(&box->head);
            }
            return box;
        }
    }
    return NULL;
}

TreasureBox* GetMapTreasureBoxes(void) {
    if (g_areaLevel == NULL) {
        return NULL;
    }
    return g_areaLevel->boxes;
}

b16 IsLevelMapRevealed(void) {
    if (g_areaLevel == NULL) {
        return false;
    }
    return !IsEventFlagSet(g_areaLevel->revealFlagBank, g_areaLevel->revealFlagIndex);
}

ExitCell* CopyExitAt(i16 x, i16 y, ExitCell* out) {
    ExitCell* exit;
    const CellKind* kind;
    u16 i;
    if (g_areaLevel == NULL) {
        return NULL;
    }
    for (exit = g_areaLevel->exits; !IsCellListEnd(&exit->head); exit++) {
        if (IsCellAt(x, y, &exit->head)) {
            kind = FindCellKind(&exit->head);
            if (kind == NULL) {
                if (!IsCellFlagSet(exit, 3)) {
                    for (i = 0; i < sizeof(ExitCell); i++) {
                        ((u8*)out)[i] = ((u8*)exit)[i];
                    }
                    return out;
                }
            } else if (kind->kind == CELL_EVENT_CHUTE && !IsCellFlagSet(exit, 6)) {
                for (i = 0; i < sizeof(ExitCell); i++) {
                    ((u8*)out)[i] = ((u8*)exit)[i];
                }
                return out;
            }
        }
    }
    return NULL;
}

void SetPanelImage(i16 image) {
    s_panelImage = image;
}

static __inline Panel* InitPanelImage(Panel* panel, i16 image, i16 count) {
    if (panel == NULL) {
        panel = AllocCleared(1, offsetof(Panel, rows) + count * sizeof(PanelRow));
        panel->image = 0;
    }
    panel->count = count;
    if (panel->image) {
        panel->image = ResetCachedImageHandle(panel->image);
    }
    panel->image = LoadMenuImage(image);
    panel->flags = 0;
    SetPanelPosition(panel, 0, 0);
    return panel;
}

Panel* CreateImagePanel(Panel* panel, i16 image, i16 count, i16 unused) {
    i16 first;
    i16 i;
    panel = InitPanelImage(panel, image, count);
    if (image == 0x12) {
        image = 0;
    } else if (image == 0x110 && count == 13) {
        image = 1;
    }
    first = s_imageFirstRow[image & 15];
    for (i = 0; i < GetPanelRowCount(panel); i++) {
        InitPanelRow(panel, i, first + i, PanelRowHandlerDefault);
    }
    return panel;
}

i16 PanelRowHandlerDefault(PanelRow* row, i16 value, i16 op) {
    ApplyRowCheck(row, value, op);
    IsPanelActive(value);
    return value;
}

Panel* CreateKindPanel(Panel* panel, i16 image, i16 count, i16 kind) {
    i16 first;
    i16 i;
    panel = InitPanelImage(panel, image, count);
    first = s_kindFirstRow[kind];
    for (i = 0; i < GetPanelRowCount(panel); i++) {
        InitPanelRow(panel, i, first + i, PanelRowHandlerDefault);
    }
    return panel;
}

Panel* CreateSequentialPanel(Panel* panel, i16 image, i16 count) {
    i16 i;
    panel = InitPanelImage(panel, image, count);
    for (i = 0; i < GetPanelRowCount(panel); i++) {
        InitPanelRow(panel, i, image + i, PanelRowHandlerDefault);
    }
    return panel;
}

Panel* CreatePositionedPanel(Panel* panel, i16 x, i16 y, i16 count, i16 kind) {
    if (s_panelImage == -1) {
        s_panelImage = 0x112;
    }
    panel = CreateKindPanel(panel, s_panelImage, count, kind);
    SetPanelPosition(
        panel,
        x == PANEL_POSITION_DEFAULT ? 0 : x,
        y == PANEL_POSITION_DEFAULT ? 0 : y
    );
    s_panelImage = -1;
    return panel;
}

Panel* ReleasePanel(Panel* panel, b16 freePanel) {
    if (panel == NULL) {
        return NULL;
    }
    ClearPanelChecks(panel);
    panel->image = ResetCachedImageHandle(panel->image);
    if (freePanel) {
        panel = FreeBlock(panel);
    }
    return panel;
}

void SetPanelRowState(Panel* panel, i16 index, u16 flags) {
    if (index < GetPanelRowCount(panel)) {
        AssignPanelRowState(panel, index, flags);
    }
}

void PaintPanel(Panel* panel, i16 mode) {
    i16 token = SaveDrawState();
    DrawPanel(panel, NULL, mode);
    RestoreDrawState(token);
}

i16 RunPanelInput(Panel* panel) {
    i16 result;
    if (panel == NULL) {
        return PANEL_INPUT_NONE;
    }
    ExchangeActivePanel(panel);
    if (!(panel->flags & PANEL_ALLOW_RIGHT_CLICK) && TakeMouseCancelSound()) {
        g_hoveredObjectId = g_selectedObjectId = -1;
        ExchangeActivePanel(NULL);
        return PANEL_INPUT_CANCELLED;
    }
    result = PollPanel(panel);
    if (result == PANEL_INPUT_NONE) {
        result = PANEL_INPUT_NONE;
    }
    ExchangeActivePanel(NULL);
    return result;
}

void ClearPanelChecksAgain(Panel* panel) {
    ClearPanelChecks(panel);
}

void SetFlagBits(u16* flags, u16 mask) {
    *flags |= mask;
}

void ClearFlagBits(u16* flags, u16 mask) {
    *flags &= ~mask;
}

i16 ToggleFlagBits(u16* flags, u16 mask) {
    *flags ^= mask;
    mask &= *flags;
    return mask;
}

b32 TestFlagBits(u16* flags, u16 mask) {
    return (*flags & mask) != 0;
}

b32 TestPanelRowFlags(Panel* panel, i16 row, u16 mask) {
    return TestFlagBits(&GetPanelRow(panel, row)->flags, mask);
}

void SetPanelRowFlags(Panel* panel, i16 row, u16 mask, i16 on) {
    if (on == false) {
        ClearFlagBits(&GetPanelRow(panel, row)->flags, mask);
        return;
    }
    SetFlagBits(&GetPanelRow(panel, row)->flags, mask);
}

b32 IsPanelRowChecked(Panel* panel, i16 row) {
    return TestPanelRowFlags(panel, row, PANEL_ROW_CHECKED);
}

void ClearPanelChecks(Panel* panel) {
    i16 i;
    for (i = 0; i < GetPanelRowCount(panel); i++) {
        ClearPanelRowCheck(GetPanelRow(panel, i));
    }
}

void SavePanelChecks(Panel* panel) {
    i16 i;
    PanelRow* row;
    for (i = 0; i < GetPanelRowCount(panel); i++) {
        row = GetPanelRow(panel, i);
        ClearFlagBits(&row->flags, PANEL_ROW_SAVED_CHECK);
        if (TestFlagBits(&row->flags, PANEL_ROW_CHECKED) == true) {
            SetFlagBits(&row->flags, PANEL_ROW_SAVED_CHECK);
        }
        ClearFlagBits(&row->flags, PANEL_ROW_SAVED_INPUT_DISABLED);
        if (TestFlagBits(&row->flags, PANEL_INPUT_DISABLED) == true) {
            SetFlagBits(&row->flags, PANEL_ROW_SAVED_INPUT_DISABLED);
        }
    }
    ClearPanelChecks(panel);
}

void RestorePanelChecks(Panel* panel) {
    i16 i;
    PanelRow* row;
    for (i = 0; i < GetPanelRowCount(panel); i++) {
        row = GetPanelRow(panel, i);
        ClearPanelRowCheck(row);
        if (TestFlagBits(&row->flags, PANEL_ROW_SAVED_CHECK) == true) {
            SetFlagBits(&row->flags, PANEL_ROW_CHECKED);
        }
        ClearFlagBits(&row->flags, PANEL_INPUT_DISABLED);
        if (TestFlagBits(&row->flags, PANEL_ROW_SAVED_INPUT_DISABLED) == true) {
            SetFlagBits(&row->flags, PANEL_INPUT_DISABLED);
        }
    }
}

void SetPanelFlags(Panel* panel, u16 mask) {
    panel->flags |= mask;
}

void ClearPanelFlags(Panel* panel, u16 mask) {
    panel->flags &= ~mask;
}
