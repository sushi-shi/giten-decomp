#include <rva.h>

#include <File/DataFile.h>
#include <File/DataFileKind.h>
#include <File/DataTableId.h>
#include <Game/AbortFlag.h>
#include <Game/ActorFlag.h>
#include <Game/Alignment.h>
#include <Game/AlignmentSide.h>
#include <Game/Analyze.h>
#include <Game/AnalyzeData.h>
#include <Game/AreaLevel.h>
#include <Game/AreaMap.h>
#include <Game/AreaNpc.h>
#include <Game/Attitude.h>
#include <Game/Automap.h>
#include <Game/AutomapData.h>
#include <Game/BagItems.h>
#include <Game/BattleEffect.h>
#include <Game/CellCode.h>
#include <Game/CellTrap.h>
#include <Game/Character.h>
#include <Game/CharacterStat.h>
#include <Game/Clock.h>
#include <Game/Condition.h>
#include <Game/ConditionAge.h>
#include <Game/DemonTable.h>
#include <Game/DoorRegion.h>
#include <Game/EquipEffect.h>
#include <Game/EquipRequirements.h>
#include <Game/Field.h>
#include <Game/FieldActor.h>
#include <Game/FieldHud.h>
#include <Game/FieldMain.h>
#include <Game/FieldMap.h>
#include <Game/FieldObject.h>
#include <Game/FieldScreen.h>
#include <Game/FieldSight.h>
#include <Game/FieldSupport.h>
#include <Game/FieldView.h>
#include <Game/GameState.h>
#include <Game/Growth.h>
#include <Game/InfoBar.h>
#include <Game/ItemEffect.h>
#include <Game/ItemMenu.h>
#include <Game/ItemRecord.h>
#include <Game/MapArea.h>
#include <Game/ModeFlags.h>
#include <Game/ObjectRecord.h>
#include <Game/ObjectRecordId.h>
#include <Game/Party.h>
#include <Game/PartyCommand.h>
#include <Game/PartyPick.h>
#include <Game/PartyReorder.h>
#include <Game/RestoreEffect.h>
#include <Game/SaveGame.h>
#include <Game/Scene.h>
#include <Game/SceneHotspot.h>
#include <Game/SkillList.h>
#include <Game/SkillUse.h>
#include <Game/StateStack.h>
#include <Game/Stats.h>
#include <Game/StatusDraw.h>
#include <Game/StatusScreen.h>
#include <Game/TreasureBox.h>
#include <Game/TreasureBoxView.h>
#include <Game/WorldMap.h>
#include <Gfx/Background.h>
#include <Gfx/Render.h>
#include <Gfx/ScreenLayer.h>
#include <Gfx/ScreenSave.h>
#include <Gfx/TextureLoad.h>
#include <Gfx/VramAccess.h>
#include <Giten/Resource.h>
#include <Input/Mouse.h>
#include <Mem/Alloc.h>
#include <Mem/Handle.h>
#include <Platform/GameCalls.h>
#include <Platform/PlatformApi.h>
#include <Script/EventFlags.h>
#include <Script/OwnedFlag.h>
#include <Script/ScriptVars.h>
#include <Sound/Sound.h>
#include <Text/Font.h>
#include <Text/TextPlane.h>
#include <Text/TextWindow.h>
#include <Text/WindowText.h>
#include <Ui/MenuBox.h>
#include <Ui/Message.h>
#include <Ui/Panel.h>
#include <Ui/PartySlotSelection.h>
#include <Util/BitSet.h>
#include <Util/Range.h>
#include <Util/Scratch.h>

#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    TRAINING_THRESHOLD_NEGATIVE_LEVEL_INDEX = 0,
    TRAINING_THRESHOLD_LEVEL_CUTOFF = 99,
    TRAINING_THRESHOLD_HIGH_LEVEL_INDEX = 99,
    TRAINING_THRESHOLD_LEVEL_ORIGIN = 1,
    TRAINING_THRESHOLD_QUADRATIC_MULTIPLIER = 3,
    TRAINING_THRESHOLD_BASE_POINTS = 7
};

enum {
    TRAINING_POINT_CAP_LEVEL = 99
};

enum {
    WORLD_MAP_EVENT_LISTS_PER_BLOCK = 2,
    WORLD_MAP_EVENT_TRIGGER_RADIUS = 2
};

enum {
    WORLD_MAP_EVENT_LIST_END_X = -1
};

enum {
    WORLD_MAP_EVENT_MARK_NONE = -1
};

i16 g_effectCondition;

static const i16 s_mentalRecoveryConditions[] = {
    CONDITION_PANIC,
    CONDITION_CONFUSION,
    CONDITION_DANCE,
    CONDITION_HIGH,
    CONDITION_HAPPY,
    CONDITION_TIPSY,
    CONDITION_LIST_END
};

static const i16 s_extendedMentalRecoveryConditions[] = {
    CONDITION_PANIC,
    CONDITION_CONFUSION,
    CONDITION_DANCE,
    CONDITION_HIGH,
    CONDITION_HAPPY,
    CONDITION_TIPSY,
    CONDITION_BLIND,
    CONDITION_BERSERK,
    CONDITION_CHARM,
    CONDITION_HALLUCINATION,
    CONDITION_STUN,
    CONDITION_LIST_END
};

static const i16 s_poisonParalysisConditions[] =
    {CONDITION_POISON, CONDITION_PARALYSIS, CONDITION_LIST_END};

static const i16 s_extendedPoisonParalysisConditions[] = {
    CONDITION_POISON,
    CONDITION_PARALYSIS,
    CONDITION_SEVERE_POISON,
    CONDITION_STONE,
    CONDITION_LIST_END
};

static const i16 s_physicalRecoveryConditions[] = {
    CONDITION_ICE,
    CONDITION_BURN,
    CONDITION_SHOCK,
    CONDITION_SUFFOCATION,
    CONDITION_STONE,
    CONDITION_POISON,
    CONDITION_PARALYSIS,
    CONDITION_LIST_END
};

static const i16 s_faintRecoveryConditions[] =
    {CONDITION_DYING, CONDITION_COLLAPSE, CONDITION_STUN, CONDITION_LIST_END};

static const i16 s_deathRecoveryConditions[] =
    {CONDITION_DEAD, CONDITION_DYING, CONDITION_COLLAPSE, CONDITION_STUN, CONDITION_LIST_END};

static const i16 s_generalRecoveryConditions[] = {
    CONDITION_DYING,  CONDITION_COLLAPSE,  CONDITION_STONE,         CONDITION_PARALYSIS,
    CONDITION_FREEZE, CONDITION_STUN,      CONDITION_SUFFOCATION,   CONDITION_BIND,
    CONDITION_SLEEP,  CONDITION_PANIC,     CONDITION_POISON,        CONDITION_HALLUCINATION,
    CONDITION_CHARM,  CONDITION_CONFUSION, CONDITION_DANCE,         CONDITION_SHOCK,
    CONDITION_ICE,    CONDITION_BURN,      CONDITION_BLIND,         CONDITION_MAGIC_SEAL,
    CONDITION_DOZE,   CONDITION_BERSERK,   CONDITION_HIGH,          CONDITION_HAPPY,
    CONDITION_TIPSY,  CONDITION_DRUNK,     CONDITION_SEVERE_POISON, CONDITION_VAMPIRE,
    CONDITION_INJURY, CONDITION_LIST_END
};

static const i16 s_specialRecoveryConditions[] = {
    CONDITION_ASH,
    CONDITION_DEAD,
    CONDITION_ZOMBIE,
    CONDITION_CURSE,
    CONDITION_SLIME,
    CONDITION_PANIC,
    CONDITION_CONFUSION,
    CONDITION_DANCE,
    CONDITION_HIGH,
    CONDITION_HAPPY,
    CONDITION_TIPSY,
    CONDITION_LIST_END
};

const i16 g_affiliationGrowthStats[BATTLE_GROUP_COUNT][2] = {
    {STAT_STRENGTH, STAT_AGILITY},
    {STAT_DEXTERITY, STAT_INTUITION},
    {STAT_MAGIC, STAT_MENTAL_STRENGTH},
    {STAT_INTELLIGENCE, STAT_CHARM},
};

static const i16 s_swappedPairOrder[4] = {0, 2, 1, 3};

static const i16 s_npcDirectionMasks[7] = {
    NPC_DIRECTION_ALL,
    NPC_DIRECTION_NORTH,
    NPC_DIRECTION_EAST,
    NPC_DIRECTION_SOUTH,
    NPC_DIRECTION_WEST,
    NPC_DIRECTION_NORTH | NPC_DIRECTION_SOUTH,
    NPC_DIRECTION_EAST | NPC_DIRECTION_WEST
};

static AutomapIcon s_mapIcons[] = {
    {CELL_SERVICE_TERMINAL, MAP_MARK_SERVICE_TERMINAL, AUTOMAP_DETAIL_BASIC},
    {CELL_EXIT, MAP_MARK_EXIT, AUTOMAP_DETAIL_BASIC},
    {CELL_STAIRS_UP, MAP_MARK_STAIRS_UP, AUTOMAP_DETAIL_BASIC},
    {CELL_STAIRS_DOWN, MAP_MARK_STAIRS_DOWN, AUTOMAP_DETAIL_BASIC},
    {CELL_ELEVATOR_LOWER_STOP, MAP_MARK_ELEVATOR, AUTOMAP_DETAIL_BASIC},
    {CELL_ELEVATOR_UPPER_STOP, MAP_MARK_ELEVATOR, AUTOMAP_DETAIL_BASIC},
    {CELL_ELEVATOR_MIDDLE_STOP, MAP_MARK_ELEVATOR, AUTOMAP_DETAIL_BASIC},
    {CELL_AREA_NPC_MASK_ALL, MAP_MARK_NPC_RECORD, AUTOMAP_DETAIL_NPCS},
    {CELL_SOFTWARE_SHOP, MAP_MARK_ELECTRIC, AUTOMAP_DETAIL_NPCS},
    {CELL_WEAPON_SHOP, MAP_MARK_WEAPONS, AUTOMAP_DETAIL_NPCS},
    {CELL_TRANSFER_DEVICE, MAP_MARK_TRANSFER, AUTOMAP_DETAIL_NPCS},
    {CELL_MEDICINE_SHOP, MAP_MARK_MEDICINE, AUTOMAP_DETAIL_NPCS},
    {CELL_HERETIC_MANSION, MAP_MARK_HERETIC, AUTOMAP_DETAIL_NPCS},
    {CELL_HOSPITAL, MAP_MARK_HOSPITAL, AUTOMAP_DETAIL_NPCS},
    {CELL_SPRING, MAP_MARK_SPRING, AUTOMAP_DETAIL_NPCS},
    {CELL_RECOVERY_HALL, MAP_MARK_RECOVERY, AUTOMAP_DETAIL_NPCS},
    {CELL_ARMOR_SHOP, MAP_MARK_DEFENSE, AUTOMAP_DETAIL_NPCS},
    {CELL_BAR, MAP_MARK_BAR, AUTOMAP_DETAIL_NPCS},
    {CELL_ITEM_SHOP, MAP_MARK_ITEMS, AUTOMAP_DETAIL_NPCS},
    {CELL_ARM_TERMINAL, MAP_MARK_ARM_TERMINAL, AUTOMAP_DETAIL_NPCS},
    {CELL_STAIRS_TO_SUBWAY_PLATFORM, MAP_MARK_STAIRS_DOWN, AUTOMAP_DETAIL_NPCS},
    {0x85, MAP_MARK_SPRING, AUTOMAP_DETAIL_NPCS},
    {0x86, MAP_MARK_SPRING, AUTOMAP_DETAIL_NPCS},
    {0x87, MAP_MARK_SPRING, AUTOMAP_DETAIL_NPCS},
    {CELL_STEPS_UP, MAP_MARK_STAIRS_UP, AUTOMAP_DETAIL_BASIC},
    {CELL_STEPS_DOWN, MAP_MARK_STAIRS_DOWN, AUTOMAP_DETAIL_BASIC},
    {CELL_AUTOMAP_BLANK, MAP_MARK_BLANK, AUTOMAP_DETAIL_BASIC},
    {CELL_CODE_TABLE_END, MAP_MARK_BLANK, AUTOMAP_DETAIL_BASIC},
};

NpcTexture g_npcTextures[12] = {
    {0xffff, 0},
    {0xffff, 0},
    {0xffff, 0},
    {0xffff, 0},
    {0xffff, 0},
    {0xffff, 0},
    {0xffff, 0},
    {0xffff, 0},
    {0xffff, 0},
    {0xffff, 0},
    {0xffff, 0},
    {0xffff, 0},
};

static i16 s_unusedWordTable[8] = {0, 0, 2, 2, 0, 0, 0, 0};

static char* s_attitudeNames[ATTITUDE_COUNT] = {
    "\210\243\212\350\223I",      // 哀願的
    "\227F\215D\223I",            // 友好的
    "\222\264\223G\221\316\223I", // 超敵対的
    "\223G\221\316\223I",         // 敵対的
    "\222\312\217\355",           // 通常
};

static i16 s_markedEventListIndex = WORLD_MAP_EVENT_MARK_NONE;

static i16 s_markedEventX = WORLD_MAP_EVENT_MARK_NONE;

static i16 s_markedEventY = WORLD_MAP_EVENT_MARK_NONE;

static i16 s_namePlane = TEXT_PLANE_NONE;

static i16 s_dataPlane = TEXT_PLANE_NONE;

static u8 s_lawChaosLetters[4] = "CNL";

static u8 s_lightDarkLetters[4] = "DNL";

static char* s_yesNo[2] = {"YES", "NO"};

static i32 s_shownMagnetite = -1;

static i32 s_shownMacca = -1;

static i16 s_shownMoonPhase = -1;

static i16 s_nextLayout = 1;

static i16 s_levelArea = -1;

static i16 s_levelIndex = -1;

static i16 s_itemMenuEquipGroup = -1;

static i16 s_itemMenuMember = -1;

i16 g_itemMenuAmmoType = -1;

static i16 s_unusedItemMenuValue = -1;

static i32 s_areaStore[MAP_AREA_COUNT] = {0};

static i16 s_mapPlane = 0;

static MapPosition s_mapPosition = {0};

static AutomapBitmap s_levelBuffer = {0};

static AreaNpc s_npcs[AREA_NPC_COUNT] = {0};

static TreasureBoxView s_viewedBox = {0};

static ItemStackList* s_itemMenuLimits = NULL;

static i32 s_events = 0;

static MenuBox* s_menu = NULL;

static CharacterCore* s_target = NULL;

static i16 s_step = ANALYZE_STEP_SHOW_NAME;

static Character* s_savedRosterEntry = NULL;

static i16 s_npcCount = 0;

static i32* s_areas = NULL;

static i16 s_mapDirection = VIEW_NORTH;

static i16 s_mapOriginX = 0;

static i16 s_mapOriginY = 0;

static i16 s_mapWidth = 0;

static i16 s_mapHeight = 0;

static i16 s_mapScreenX = 0;

static i16 s_mapScreenY = 0;

static b16 s_mapActive = false;

static i16 s_mapDetail = AUTOMAP_DETAIL_NONE;

static Panel* s_mapPanel = NULL;

static AutomapBitmap* s_levelBitmap = NULL;

static Panel* s_activePanel = NULL;

static i16 s_panelSilent = 0;

static i32 s_learnableSkillTable = 0;

static i32 s_learnableSkillRequirements = 0;

static i32 s_itemMenuStock = 0;

static MenuBox* s_itemMenu = NULL;

static b16 s_hideItemMenuTotal = false;

static i32 s_roomRegions = 0;

static i32 s_prevRegions = 0;

static i16 s_reorderFirst = 0;

static i16 s_reorderSecond = 0;

static char s_emptyItemLine[1] = "";

void PrepareViewedTreasureBox(void) {
    TreasureBox* box = FindTreasureBoxAt(g_viewCellX, g_viewCellY, 0);
    if (box) {
        IsTreasureBoxOpen(box);
        GetApproachOffset(g_viewLateral, g_viewDepth);
        s_viewedBox.position = g_party.field.pos;
        s_viewedBox.position.x = g_viewLateral;
        s_viewedBox.position.y = g_viewDepth;
        memcpy(&s_viewedBox.sprite.cellX, &box->head, sizeof(box->head.x) + sizeof(box->head.y));
    }
}

void EvaluateHotspotTreasureFrame(i32 index) {
    SceneSprite* sprite = GetHotspotSprite(index);
    TreasureBox* box = FindTreasureBoxAt(sprite->cellX, sprite->cellY, 0);
    i16 frame;
    if (box == NULL) {
        return;
    }
    frame = IsTreasureBoxOpen(box);
    if (frame == 1) {
        return;
    }
    frame++;
    switch (box->head.code) {
        case CELL_TREASURE_BOX_FOURTH_FRAME_PAIR:
            frame += 2;
        case CELL_TREASURE_BOX_LOWER_TEXTURE_HALF:
            frame += 2;
        case CELL_TREASURE_BOX_SECOND_FRAME_PAIR:
            frame += 2;
    }
}

b16 RunPartyReorder(void) {
    i16 slot;
    switch (GetGamePhase()) {
        case REORDER_PHASE_OPEN:
            NextGamePhase();
            NextGamePhase();
            break;
        case REORDER_PHASE_CLOSE:
            ReturnFromGameState();
            FlushStatusRedraw(true);
            break;
        case REORDER_PHASE_PICK_FIRST:
            s_reorderFirst = PickReorderSlot();
            if (s_reorderFirst == REORDER_PICK_PENDING) {
                break;
            }
            if (s_reorderFirst < 0) {
                ClearPartySlotSelection();
                PrevGamePhase();
            } else {
                NextGamePhase();
            }
            break;
        case REORDER_PHASE_PICK_SECOND:
            s_reorderSecond = PickReorderSlot();
            if (s_reorderSecond == REORDER_PICK_PENDING) {
                break;
            }
            ClearPartySlotSelection();
            if (s_reorderSecond < 0) {
                PrevGamePhase();
                FlushStatusRedraw(true);
                break;
            }
            ExchangePartySlot(
                s_reorderFirst,
                ExchangePartySlot(s_reorderSecond, GetPartySlot(s_reorderFirst))
            );
            MarkPickDone();
            SetGamePhase(REORDER_PHASE_CLOSE);
            for (s_reorderFirst = 0; s_reorderFirst < PARTY_ROW_SIZE; s_reorderFirst++) {
                if (GetPartySlot(s_reorderFirst) >= 0) {
                    return false;
                }
            }
            for (slot = PARTY_ROW_SIZE; slot < PARTY_SIZE; slot++) {
                s_reorderFirst = GetPartySlot(slot);
                if (s_reorderFirst >= 0) {
                    s_reorderFirst = ExchangePartySlot(slot - PARTY_ROW_SIZE, s_reorderFirst);
                    ExchangePartySlot(slot, s_reorderFirst);
                }
            }
            break;
    }
    return false;
}

i16 PickReorderSlot(void) {
    if (!PollPartySlotSelection(PARTY_SLOT_ANY)) {
        return REORDER_PICK_PENDING;
    }
    if (g_selectedObjectId < 0) {
        return REORDER_PICK_CANCELLED;
    }
    ResetTextPlaneHighlight(g_infoPlane);
    return g_selectedObjectId;
}

static void AnalyzeMenuHandler(MenuBox* menu, i16 index, i16 event);

void SetAnalyzeTarget(CharacterCore* target) {
    s_target = target;
}

i16 RunAnalyzeWindow(void) {
    CharacterCore* target = s_target;
    i16 choice;

    switch (s_step) {
        case ANALYZE_STEP_CLOSE:
            if (s_menu != NULL) {
                s_menu = DestroyMenuBox(s_menu);
            }
            if (s_dataPlane != TEXT_PLANE_NONE) {
                s_dataPlane = CloseTextWindow(s_dataPlane);
            }
            if (s_namePlane != TEXT_PLANE_NONE) {
                s_namePlane = CloseTextWindow(s_namePlane);
            }
            s_step++;
            return SUBSTATE_FINISHED;

        case ANALYZE_STEP_SHOW_NAME:
            if (target == NULL) {
                return SUBSTATE_FINISHED;
            }
            if (IsEventFlagSet(EVENT_FLAG_BANK_OWNED, OWNED_DAS_V1_0)
                && IsEventFlagSet(EVENT_FLAG_BANK_OWNED, OWNED_DAS_V1_1)
                && IsEventFlagSet(EVENT_FLAG_BANK_OWNED, OWNED_DAS_V2_0)) {
                ShowMessage(
                    "\202c\202`\202r\202\252\203C\203\223\203X\203g\203D\201["
                    "\203\213\202\263\202\352\202\304\202\242\202\334\202\271\202\361",
                    -1
                );
                s_step = ANALYZE_STEP_CLOSE;
                return SUBSTATE_RUNNING;
            }
            s_namePlane = CreateTextPlane(15, 0);
            EraseTextPlaneText(s_namePlane);
            SetTextPlaneCursor(s_namePlane, 0, 0);
            sprintf(
                g_scratchBuffer,
                "%s\201@%s\n", // %s　%s
                GetDemonRaceName(target->id),
                target->namePrefix
            );
            PrintWindowText(s_namePlane, g_scratchBuffer, TEXT_ATTR_DEFAULT, 0, true);
            RepaintTextPlane(s_namePlane, -2);
            s_step++;
            return SUBSTATE_RUNNING;

        case ANALYZE_STEP_SHOW_DATA:
            if (IsEventFlagSet(EVENT_FLAG_BANK_OWNED, OWNED_DAS_V1_1)
                && IsEventFlagSet(EVENT_FLAG_BANK_OWNED, OWNED_DAS_V2_0)) {
                s_step++;
                return SUBSTATE_RUNNING;
            }
            if (!HasAnalyzeData(target->id)) {
                PrintWindowText(
                    s_namePlane,
                    "\203A\203i\203\211\203C\203Y\203f\201[\203^"
                    "\202\252\202\240\202\350\202\334\202\271\202\361\n",
                    TEXT_ATTR_DEFAULT,
                    1,
                    true
                );
                s_step++;
                return SUBSTATE_RUNNING;
            }
            s_step++;
            s_dataPlane = CreateTextPlane(16, 0);
            EraseTextPlaneText(s_dataPlane);
            SetTextPlaneCursor(s_dataPlane, 0, 0);
            sprintf(
                g_scratchBuffer,
                "\221\256\220\253\201@ %c/%c\n", // 属性　 %c/%c
                s_lightDarkLetters[GetAlignmentClassA(target) + 1],
                s_lawChaosLetters[GetAlignmentClassB(target) + 1]
            );
            PrintWindowText(s_dataPlane, g_scratchBuffer, TEXT_ATTR_DEFAULT, 0, true);
            sprintf(g_scratchBuffer, "\203\214\203x\203\213 L%2d\n", target->level); // レベル L%2d
            PrintWindowText(s_dataPlane, g_scratchBuffer, TEXT_ATTR_DEFAULT, 0, true);
            sprintf(
                g_scratchBuffer,
                "\202g\202o   %d/%d\n",
                target->pools.hp.cur,
                target->pools.hp.max
            );
            PrintWindowText(s_dataPlane, g_scratchBuffer, TEXT_ATTR_DEFAULT, 0, true);
            sprintf(
                g_scratchBuffer,
                "\202l\202o   %d/%d\n",
                target->pools.mp.cur,
                target->pools.mp.max
            );
            PrintWindowText(s_dataPlane, g_scratchBuffer, TEXT_ATTR_DEFAULT, 0, true);
            sprintf(g_scratchBuffer, "\221\324\223x   %s\n", s_attitudeNames[target->attitude]);
            PrintWindowText(s_dataPlane, g_scratchBuffer, TEXT_ATTR_DEFAULT, 0, true);
            sprintf(
                g_scratchBuffer,
                "\217\363\221\324   %s\n",
                GetFirstConditionName(GetCharacterConditions(target))
            );
            PrintWindowText(s_dataPlane, g_scratchBuffer, TEXT_ATTR_DEFAULT, 0, true);
            RepaintTextPlane(s_dataPlane, -2);
            return SUBSTATE_RUNNING;

        case ANALYZE_STEP_WAIT:
            if (TakeMouseLeftClick()) {
                s_step++;
                return SUBSTATE_RUNNING;
            }
            if (TakeMouseCancelSound()) {
                s_step = ANALYZE_STEP_CLOSE;
                return SUBSTATE_RUNNING;
            }
            break;

        case ANALYZE_STEP_OFFER_DETAIL:
            if (IsEventFlagSet(EVENT_FLAG_BANK_OWNED, OWNED_DAS_V2_0)
                || !HasAnalyzeData(target->id)) {
                s_step = ANALYZE_STEP_CLOSE;
                return SUBSTATE_RUNNING;
            }
            PrintWindowText(
                s_namePlane,
                "\217\332\215\327\203A\203i\203\211\203C\203Y\202\265\202\334\202\267\202\251\201H"
                "\n",
                TEXT_ATTR_DEFAULT,
                1,
                true
            );
            s_menu = CreateMenuBox(s_menu, 16, 2);
            SetMenuItems(s_menu, 5, s_yesNo, 2, AnalyzeMenuHandler);
            SetTextPlaneFirstSelectableRow(s_menu->plane, 0, false);
            SetTextPlaneHighlightMode(s_menu->plane, TEXT_HIGHLIGHT_FOREGROUND_BACKGROUND);
            s_step++;
            return SUBSTATE_RUNNING;

        case ANALYZE_STEP_RUN_MENU:
            choice = RunMenu(s_menu);
            if (choice == TEXT_EVENT_NONE) {
                break;
            }
            s_menu = DestroyMenuBox(s_menu);
            s_step++;
            if (choice >= TEXT_EVENT_NONE && g_selectedObjectId >= 0) {
                break;
            }
            s_step = ANALYZE_STEP_CLOSE;
            return SUBSTATE_RUNNING;

        case ANALYZE_STEP_SHOW_DETAIL: {
            Character* copy;

            s_step++;
            copy = GetCharacter(ANALYZE_ROSTER_ENTRY);
            copy->core = *target;
            s_savedRosterEntry = GetRosterEntry(ANALYZE_ROSTER_ENTRY);
            SetRosterEntry(ANALYZE_ROSTER_ENTRY, copy);
            SetStatusAnalyzeMode(true);
            PushGameState(GAME_STATE_STATUS);
            s_dataPlane = CloseTextWindow(s_dataPlane);
            s_namePlane = CloseTextWindow(s_namePlane);
            return SUBSTATE_RUNNING;
        }

        case ANALYZE_STEP_END_DETAIL: {
            Character* copy;

            s_step = ANALYZE_STEP_CLOSE;
            SetStatusAnalyzeMode(false);
            SetRosterEntry(ANALYZE_ROSTER_ENTRY, s_savedRosterEntry);
            s_savedRosterEntry = NULL;
            copy = GetCharacter(ANALYZE_ROSTER_ENTRY);
            InitWordList(GetCharacterSkills(GetCharacterCore(copy)), 0);
            break;
        }
    }
    return SUBSTATE_RUNNING;
}

static void AnalyzeMenuHandler(MenuBox* menu, i16 index, i16 event) {
    char** items = menu->items.text;

    switch (event) {
        case MENU_EVENT_DESTROY:
            menu->items.text = NULL;
            menu->itemCount = 0;
            break;
        case MENU_EVENT_ADD_ROW:
            AddMenuLine(
                menu->plane,
                items[index],
                TEXT_ATTR_OPAQUE | TEXT_ATTR(TEXT_COLOR_YELLOW, TEXT_COLOR_BLACK, TEXT_COLOR_BLACK),
                -index,
                MENU_LINE_NORMAL
            );
            break;
    }
}

void FreeWorldMapEvents(void) {
    s_events = FreeHandle(s_events);
}

void LoadWorldMapEvents(void) {
    FILE* fp;
    FreeWorldMapEvents();
    fp = OpenDataFile(DATA_TABLE_WORLD_EVENTS, DATA_FILE_TABLE, 0);
    s_events = ReadRawHandle(fp);
    CloseDataFile(fp);
}

#define SetMarkedWorldMapEvent(listIndexValue, xValue, yValue)                                     \
    do {                                                                                           \
        s_markedEventListIndex = (listIndexValue);                                                 \
        s_markedEventX = (xValue);                                                                 \
        s_markedEventY = (yValue);                                                                 \
    } while (0)

void MarkWorldMapEventSpot(i16 x, i16 y) {
    i16 block = GetWorldMapBlock(x, y);
    x = GetWorldBlockX(x);
    y = GetWorldBlockY(y);
    SetMarkedWorldMapEvent(block * WORLD_MAP_EVENT_LISTS_PER_BLOCK + IsOddMapLayer(), x, y);
}

b16 PrepareNearbyWorldMapEvent(i16 x, i16 y) {
    i16 block = GetWorldMapBlock(x, y);
    i16 left;
    i16 top;
    b16 foundMarked;
    i16 index;
    WorldMapEventTable* table;
    WorldMapEvent* events;
    x = GetWorldBlockX(x);
    y = GetWorldBlockY(y);
    left = x - WORLD_MAP_EVENT_TRIGGER_RADIUS;
    x += WORLD_MAP_EVENT_TRIGGER_RADIUS;
    top = y - WORLD_MAP_EVENT_TRIGGER_RADIUS;
    y += WORLD_MAP_EVENT_TRIGGER_RADIUS;
    block = block * WORLD_MAP_EVENT_LISTS_PER_BLOCK + IsOddMapLayer();
    table = HandleReadPtr(s_events);
    events = OffsetBy(table, table->offsets[block]);
    foundMarked = false;
    for (index = 0; events[index].x != WORLD_MAP_EVENT_LIST_END_X; index++) {
        if (events[index].x >= left && events[index].x <= x && events[index].y >= top
            && events[index].y <= y) {
            if ((events[index].flagBank || events[index].flagIndex)
                && IsEventFlagSet(events[index].flagBank, events[index].flagIndex)) {
                continue;
            }
            if (events[index].x == s_markedEventX && events[index].y == s_markedEventY
                && block == s_markedEventListIndex) {
                foundMarked = true;
            } else {
                SetMarkedWorldMapEvent(block, events[index].x, events[index].y);
                SetSceneCell(&events[index]);
                SetSceneScriptFromCell(
                    offsetof(WorldMapEvent, script),
                    offsetof(WorldMapEvent, entry)
                );
                return true;
            }
        }
    }
    if (!foundMarked) {
        SetMarkedWorldMapEvent(
            WORLD_MAP_EVENT_MARK_NONE,
            WORLD_MAP_EVENT_MARK_NONE,
            WORLD_MAP_EVENT_MARK_NONE
        );
    }
    return false;
}

#define InitItemMenuContext(menu, divisor, modeValue, totalVariable)                               \
    do {                                                                                           \
        (menu)->context.item.priceDivisor = (divisor);                                             \
        (menu)->context.item.mode = (modeValue);                                                   \
        (menu)->context.item.totalVar = (totalVariable);                                           \
    } while (0)

void SetItemMenuCharacter(i16 member) {
    i16 ammo;
    i16 group;
    if (member == CHARACTER_ID_NONE) {
        if (s_itemMenuEquipGroup != -1 && s_itemMenu) {
            RequestMenuRedraw(s_itemMenu);
        }
        s_itemMenuEquipGroup = -1;
        s_itemMenuMember = CHARACTER_ID_NONE;
        g_itemMenuAmmoType = -1;
        return;
    }
    ammo = GetGunAmmoType(GetCharacterCore(GetCharacterById(member)));
    s_itemMenuMember = member;
    group = ReadObjectRecordField(member, offsetof(ObjectRecord, equipGroup), sizeof(i16));
    if (s_itemMenu && (s_itemMenuEquipGroup != group || g_itemMenuAmmoType != ammo)) {
        RequestMenuRedraw(s_itemMenu);
    }
    g_itemMenuAmmoType = ammo;
    s_itemMenuEquipGroup = group;
}

i16 StepItemBuyMenu(i16* step) {
    switch (*step) {
        case ITEM_MENU_STEP_OPEN: {
            i16 count;
            i16* items = AllocItemMenuStock(GetSceneCellKind(), &count);
            ItemStackList* list = CreateItemMenuEntries(items, count);
            FreeBlock(items);
            s_itemMenu = CreateItemMenu(s_itemMenu, list, count);
            InitItemMenuContext(
                s_itemMenu,
                ITEM_PRICE_DIVISOR_BUY,
                ITEM_MENU_MODE_SHOP,
                ITEM_MENU_TOTAL_VAR
            );
            (*step)++;
            return SUBSTATE_RUNNING;
        }
        case ITEM_MENU_STEP_RUN: {
            i16 result = RunMenu(s_itemMenu);
            if (result == TEXT_EVENT_CANCEL || result == TEXT_EVENT_NONE) {
                return SUBSTATE_RUNNING;
            }
            if (result == TEXT_EVENT_CHOOSE_RIGHT) {
                result = -1;
            }
            AdjustItemMenuCount(s_itemMenu, g_hoveredObjectId, result, ITEM_STACK_STANDARD_LIMIT);
            return SUBSTATE_RUNNING;
        }
        case ITEM_MENU_STEP_CLOSE:
            s_itemMenu = DestroyMenuBox(s_itemMenu);
            return SUBSTATE_FINISHED;
    }
}

MenuBox* CreateItemMenu(MenuBox* old, ItemStackList* entries, i16 count) {
    MenuBox* menu;
    SetItemMenuCharacter(CHARACTER_ID_NONE);
    menu = CreateMenuBox(old, 0x19, 2);
    MoveMenuBox(menu, -8, -22);
    SetMenuItems(menu, ITEM_MENU_ROWS, entries, count, ItemMenuHandler);
    SetTextPlaneCancelEnabled(menu->plane, 0);
    SetTextPlaneFirstSelectableRow(menu->plane, 0, true);
    menu->list->flags |= 2;
    return menu;
}

void ItemMenuHandler(MenuBox* menu, i16 index, i16 event) {
    ItemStackList* list = GetMenuItemList(menu);
    i16 i;
    switch (event) {
        case MENU_EVENT_DESTROY:
            if (menu->context.item.mode != ITEM_MENU_MODE_SCRIPT) {
                ClearPool();
                for (i = 0; i < menu->itemCount; i++) {
                    if (GetItemStackCount(GetItemListEntry(list, i))) {
                        AddToPool(
                            GetItemListItem(list, i),
                            GetItemStackCount(GetItemListEntry(list, i))
                        );
                    }
                }
                SetScriptLongVar(
                    ITEM_MENU_TOTAL_VAR,
                    GetItemMenuTotal(list, 1, menu->context.item.priceDivisor)
                );
            }
            s_itemMenuLimits = FreeBlock(s_itemMenuLimits);
            menu->items.itemList = FreeBlock(list);
            menu->itemCount = 0;
            break;
        case MENU_EVENT_ADD_ROW: {
            ItemStack* entry = GetItemListEntry(list, index);
            i32 color = TEXT_ATTR_FLAG1 | TEXT_ATTR_OPAQUE
                        | TEXT_ATTR(TEXT_COLOR_WHITE, TEXT_COLOR_RED, TEXT_COLOR_BLACK);
            i32 price = FormatItemMenuEntry(*entry, 1, menu->context.item.priceDivisor);
            ItemRecord* record = GetLoadedRecord(GetItemStackItem(entry));
            if (!GetItemRecordPrice(record)) {
                AddMenuLine(
                    menu->plane,
                    g_scratchBuffer,
                    TEXT_ATTR_OPAQUE | TEXT_ATTR_FLAG1
                        | TEXT_ATTR(TEXT_COLOR_RED, TEXT_COLOR_BLACK, TEXT_COLOR_BLACK),
                    GetItemStackItem(entry),
                    MENU_LINE_DISABLED
                );
            } else {
                if (menu->context.item.mode == ITEM_MENU_MODE_SHOP
                    && menu->context.item.priceDivisor == ITEM_PRICE_DIVISOR_BUY) {
                    if (CompareMacca(-1, price) < 0) {
                        color = TEXT_ATTR_FLAG1 | TEXT_ATTR_OPAQUE
                                | TEXT_ATTR(TEXT_COLOR_RED, TEXT_COLOR_BLACK, TEXT_COLOR_BLACK);
                    }
                }
                AddMenuLine(
                    menu->plane,
                    g_scratchBuffer,
                    color,
                    GetItemStackItem(entry),
                    menu->context.item.mode == ITEM_MENU_MODE_SCRIPT
                );
            }
            break;
        }
        case MENU_EVENT_END_PAGE: {
            i32 total;
            if (menu->context.item.mode == ITEM_MENU_MODE_SCRIPT) {
                total = GetScriptLongVar(menu->context.item.totalVar);
            } else {
                total = GetItemMenuTotal(list, 1, menu->context.item.priceDivisor);
            }
            DrawItemMenuTotal(menu->plane, total, false, index - menu->cursor);
            break;
        }
    }
}

i32 FormatItemMenuEntry(ItemStack entry, i32 numerator, i32 denominator) {
    char marker = ' ';
    ItemRecord* record = GetLoadedRecord(GetItemStackItem(&entry));
    i16 equipGroup = GetItemEquipCode(record);
    i32 price;
    if (EquipPartOfItem(record) >= 0 && s_itemMenuEquipGroup != -1) {
        if (GetItemCategory(GetItemStackItem(&entry)) == EQUIP_PART_ACCESSORY) {
            CharacterCore* member = GetCharacterCore(GetCharacterById(s_itemMenuMember));
            if (member && CanEquipItem(member, GetItemStackItem(&entry)) > 0) {
                marker = 'E';
            }
        } else if (CanGroupEquip(s_itemMenuEquipGroup, equipGroup)) {
            CharacterCore* member;
            marker = 'E';
            member = GetCharacterCore(GetCharacterById(s_itemMenuMember));
            record = GetLoadedRecord(GetItemStackItem(&entry));
            if (GetItemRecordKind(record) == ITEM_KIND_GUN
                && GetBattleStatShown(member, BATTLE_STAT_GUN_LEVEL) > 0) {
                if (LacksItemRequiredStats(
                        member,
                        record,
                        GetBattleStatShown(member, BATTLE_STAT_GUN_LEVEL)
                    )) {
                    marker = 'e';
                }
            } else if (LacksItemRequiredStats(member, record, ITEM_REQUIREMENT_NO_STAT_BONUS)) {
                marker = 'e';
            }
        }
    }
    record = GetLoadedRecord(GetItemStackItem(&entry));
    price = ScaleItemPrice(GetItemRecordPrice(record), numerator, denominator, 1);
    if (GetItemRecordPrice(record)) {
        if (!GetItemStackCount(&entry)) {
            sprintf(
                g_scratchBuffer,
                "%c %-22.22s %6ld   ",
                marker,
                GetItemRecordName(record),
                price
            );
        } else {
            sprintf(
                g_scratchBuffer,
                "%c %-22.22s %6ldx%2d",
                marker,
                GetItemRecordName(record),
                price,
                GetItemStackCount(&entry)
            );
        }
    } else {
        if (!GetItemStackCount(&entry)) {
            sprintf(g_scratchBuffer, "%c %-22.22s          ", marker, GetItemRecordName(record));
        } else {
            sprintf(g_scratchBuffer, "%c %-22.22s          ", marker, GetItemRecordName(record));
        }
    }
    return price;
}

i32 ScaleItemPrice(i32 price, i32 numerator, i32 denominator, i16 count) {
    return numerator * price / denominator * count;
}

i32 GetItemMenuTotal(ItemStackList* list, i32 numerator, i32 denominator) {
    i16 i;
    i32 total = 0;
    for (i = 0; i < GetItemListCount(list); i++) {
        ItemRecord* record = GetLoadedRecord(GetItemListItem(list, i));
        total += ScaleItemPrice(
            GetItemRecordPrice(record),
            numerator,
            denominator,
            GetItemStackCount(GetItemListEntry(list, i))
        );
    }
    return total;
}

void DrawItemMenuTotal(i16 plane, i32 total, b16 redraw, i16 line) {
    if (!redraw) {
        if (!s_hideItemMenuTotal) {
            sprintf(g_scratchBuffer, "                \215\207\214\166 %10ld   ", total);
        } else {
            sprintf(g_scratchBuffer, "                \215\207\214\166 ");
            s_hideItemMenuTotal = false;
        }
        for (; line < ITEM_MENU_ROWS; line++) {
            AddMenuLine(
                plane,
                s_emptyItemLine,
                TEXT_ATTR_OPAQUE | TEXT_ATTR(TEXT_COLOR_WHITE, TEXT_COLOR_BLACK, TEXT_COLOR_BLACK),
                -1,
                MENU_LINE_DISABLED
            );
        }
        AddMenuLine(
            plane,
            g_scratchBuffer,
            TEXT_ATTR_OPAQUE | TEXT_ATTR(TEXT_COLOR_WHITE, TEXT_COLOR_BLACK, TEXT_COLOR_BLACK),
            -1,
            MENU_LINE_DISABLED
        );
    } else {
        sprintf(g_scratchBuffer, "\215\207\214\166 %10ld   ", total);
        SetTextPlaneCursorLine(plane, 16, ITEM_MENU_ROWS);
        PrintWindowText(
            plane,
            g_scratchBuffer,
            TEXT_ATTR_OPAQUE | TEXT_ATTR(TEXT_COLOR_WHITE, TEXT_COLOR_BLACK, TEXT_COLOR_BLACK),
            1,
            true
        );
    }
}

void AdjustItemMenuCount(MenuBox* menu, i16 row, i16 delta, i16 limit) {
    ItemStackList* list = GetMenuItemList(menu);
    i16 index = menu->cursor + row;
    i16 previous = GetItemStackCount(GetItemListEntry(list, index));
    i16 count;
    i16 attr;
    i32 total;
    if (GetItemKind(GetItemListItem(list, index)) == ITEM_KIND_AMMO) {
        delta *= 10;
    }
    count = AddClampShort(GetItemStackCount(GetItemListEntry(list, index)), delta, 0, limit);
    if (count != previous) {
        SetItemStackCount(GetItemListEntry(list, index), count);
        FormatItemMenuEntry(*GetItemListEntry(list, index), 1, menu->context.item.priceDivisor);
        attr = GetMenuLineAttr(menu->plane, row);
        ResetTextPlaneHighlight(menu->plane);
        SetTextPlaneCursorLine(menu->plane, 0, row);
        SetMenuLineText(menu->plane, row, g_scratchBuffer);
        PrintWindowText(menu->plane, g_scratchBuffer, attr, 1, true);
        total = GetItemMenuTotal(list, 1, menu->context.item.priceDivisor);
        DrawItemMenuTotal(menu->plane, total, true, ITEM_MENU_ROWS);
    }
}

ItemStackList* CreateItemMenuEntries(i16* items, i16 count) {
    ItemStackList* list =
        AllocCleared(1, offsetof(ItemStackList, entries) + count * sizeof(ItemStack));
    i16 i;
    list->count = count;
    for (i = 0; i < count; i++) {
        GetItemListEntry(list, i)->item = items[i];
        GetItemListEntry(list, i)->count = 0;
    }
    return list;
}

b16 RunItemBuyMenu(void) {
    i16 step;
    i16 result;
    switch (GetGamePhase()) {
        case ITEM_MENU_PHASE_ENTER:
            NextGamePhase();
            break;
        case ITEM_MENU_PHASE_RUN:
            step = GetGameStep();
            result = StepItemBuyMenu(&step);
            SetGameStep(step);
            if (result == SUBSTATE_FINISHED) {
                NextGamePhase();
            }
            break;
        case ITEM_MENU_PHASE_RETURN:
            ReturnFromGameState();
            break;
    }
    return false;
}

i16 StepItemSellMenu(i16* step) {
    ItemStackList* list;
    switch (*step) {
        case ITEM_MENU_STEP_OPEN: {
            i16 i;
            s_itemMenuLimits = CopyBagEntries(0, BAG_ORDINARY_ENTRY_COUNT, NULL);
            list = CopyBagEntries(0, BAG_ORDINARY_ENTRY_COUNT, NULL);
            for (i = 0; i < GetItemListCount(list); i++) {
                GetItemListEntry(list, i)->count = 0;
            }
            s_itemMenu = CreateItemMenu(s_itemMenu, list, GetItemListCount(list));
            InitItemMenuContext(
                s_itemMenu,
                ITEM_PRICE_DIVISOR_SELL,
                ITEM_MENU_MODE_SHOP,
                ITEM_MENU_TOTAL_VAR
            );
            (*step)++;
            return SUBSTATE_RUNNING;
        }
        case ITEM_MENU_STEP_RUN: {
            i16 result;
            result = RunMenu(s_itemMenu);
            if (result == TEXT_EVENT_CANCEL || result == TEXT_EVENT_NONE) {
                return SUBSTATE_RUNNING;
            }
            if (result == TEXT_EVENT_CHOOSE_RIGHT) {
                result = -1;
            }
            AdjustItemMenuCount(
                s_itemMenu,
                g_hoveredObjectId,
                result,
                GetItemStackCount(
                    GetItemListEntry(s_itemMenuLimits, s_itemMenu->cursor + g_hoveredObjectId)
                )
            );
            return SUBSTATE_RUNNING;
        }
        case ITEM_MENU_STEP_CLOSE:
            s_itemMenu = DestroyMenuBox(s_itemMenu);
            return SUBSTATE_FINISHED;
    }
}

b16 RunItemSellMenu(void) {
    i16 step;
    i16 result;
    switch (GetGamePhase()) {
        case ITEM_MENU_PHASE_ENTER:
            NextGamePhase();
            break;
        case ITEM_MENU_PHASE_RUN:
            step = GetGameStep();
            result = StepItemSellMenu(&step);
            SetGameStep(step);
            if (result == SUBSTATE_FINISHED) {
                NextGamePhase();
            }
            break;
        case ITEM_MENU_PHASE_RETURN:
            ReturnFromGameState();
            break;
    }
    return false;
}

void RefreshScriptItemMenuTotal(void) {
    DrawItemMenuTotal(
        s_itemMenu->plane,
        GetScriptLongVar(s_itemMenu->context.item.totalVar),
        true,
        ITEM_MENU_ROWS
    );
}

void OpenScriptItemMenu(i16 totalVar, i16 selling) {
    ItemStack* entries;
    i16 count;
    ItemStackList* list;
    SetItemMenuCharacter(CHARACTER_ID_NONE);
    entries = GetPoolEntries();
    count = CountPoolEntries();
    list = CopyItemMenuEntries(entries, count);
    s_itemMenu = CreateItemMenu(s_itemMenu, list, count);
    InitItemMenuContext(
        s_itemMenu,
        selling ? ITEM_PRICE_DIVISOR_SELL : ITEM_PRICE_DIVISOR_BUY,
        ITEM_MENU_MODE_SCRIPT,
        totalVar
    );
    s_hideItemMenuTotal = true;
    RunMenu(s_itemMenu);
    s_hideItemMenuTotal = false;
    RefreshScriptItemMenuTotal();
}

ItemStackList* CopyItemMenuEntries(ItemStack* entries, i16 count) {
    ItemStackList* list =
        AllocCleared(1, offsetof(ItemStackList, entries) + count * sizeof(ItemStack));
    i16 i;
    list->count = count;
    for (i = 0; i < count; i++) {
        *GetItemListEntry(list, i) = entries[i];
    }
    return list;
}

void PollScriptItemMenu(void) {
    if (s_itemMenu && s_itemMenu->context.item.mode == ITEM_MENU_MODE_SCRIPT) {
        RunMenu(s_itemMenu);
    }
}

void CloseItemMenu(void) {
    s_itemMenu = DestroyMenuBox(s_itemMenu);
}

i16* GetItemMenuStock(i16 index) {
    ItemMenuStockTable* table = HandleReadPtr(s_itemMenuStock);
    if (index < 0 || index >= table->count) {
        index = 16;
    }
    return OffsetBy(table, table->offsets[index]);
}

void LoadItemMenuStock(void) {
    if (s_itemMenuStock == HANDLE_NONE) {
        FILE* fp = OpenDataFile(DATA_TABLE_ITEM_MENU_STOCK, DATA_FILE_TABLE, 0);
        s_itemMenuStock = ReadRawHandle(fp);
        CloseDataFile(fp);
    }
}

i16 CountItemMenuStock(i16 index) {
    i16 count = 0;
    i16* items;
    LoadItemMenuStock();
    items = GetItemMenuStock(index);
    while (*items != ITEM_STOCK_END) {
        items++;
        count++;
    }
    return count;
}

i16 CopyItemMenuStock(i16 index, i16* items) {
    i16 count = 0;
    i16* stock;
    LoadItemMenuStock();
    stock = GetItemMenuStock(index);
    while (*stock != ITEM_STOCK_END) {
        items[count++] = *stock++;
    }
    return count;
}

i16* AllocItemMenuStock(i16 index, i16* count) {
    i16* items;
    *count = CountItemMenuStock(index);
    items = AllocCleared(*count, sizeof(i16));
    CopyItemMenuStock(index, items);
    return items;
}

void LoadLearnableSkillTables(void) {
    FILE* fp = OpenDataFile(DATA_TABLE_LEARNABLE_SKILLS, DATA_FILE_TABLE, 0);
    s_learnableSkillTable = ReadRawHandle(fp);
    CloseDataFile(fp);
    fp = OpenDataFile(DATA_TABLE_SKILL_LEARNING_REQUIREMENTS, DATA_FILE_TABLE, 0);
    s_learnableSkillRequirements = ReadRawHandle(fp);
    CloseDataFile(fp);
}

i16* GetLearnableSkillList(i16 id, i16 source) {
    i16 key;
    i16 i;
    LearnableSkillTable* table;
    if (id == HUMAN_KATSURAGI) {
        key = GetCharacterAffiliation(GetRosterCharacter(ROSTER_LEADER), source);
        key = -1 - key;
    } else {
        key = FindCharacter(id);
        if (key < 0) {
            return NULL;
        }
    }
    table = HandleReadPtr(s_learnableSkillTable);
    for (i = 0; i < table->count; i++) {
        if (table->entries[i].character == key) {
            return OffsetBy(table, table->entries[i].offset);
        }
    }
    return NULL;
}

i16 TakeLearnableSkill(CharacterCore* character, i16* skills) {
    i16 id = character->id;
    i16 i;
    i16 skill;
    i16 j;
    for (i = 0; skills[i] != SKILL_LIST_END; i++) {
        if (ContainsWord(GetCharacterSkills(character), skills[i])) {
            continue;
        }
        if (id == HUMAN_KATSURAGI) {
            i16 found = -1;
            LearnableSkillRequirement* requirements = HandleReadPtr(s_learnableSkillRequirements);
            for (j = 0; requirements[j].skill != SKILL_LIST_END; j++) {
                if (requirements[j].skill == skills[i]) {
                    found = j;
                    break;
                }
            }
            if (found != -1 && !IsFlagWordConditionFalse(&requirements[found].condition)) {
                continue;
            }
        }
        if (RollSkillLearning(character, skills[i])) {
            break;
        }
    }
    skill = skills[i];
    if (skill == SKILL_LIST_END) {
        skills[0] = SKILL_LIST_END;
        return SKILL_LIST_END;
    }
    i++;
    for (j = 0; skills[i + j] != SKILL_LIST_END; j++) {
        skills[j] = skills[i + j];
    }
    skills[j] = SKILL_LIST_END;
    return skill;
}

i16 PickGrowthStats(CharacterCore* character, i16* picks, i16 turn) {
    memset(picks, -1, AFFILIATION_COUNT * sizeof(i16));
    if (GetCharacterAffiliation(character, 2) >= 0) {
        picks[0] =
            GetAffiliationGrowthStat(GetCharacterAffiliation(character, 0), RandomAverage(0, 1, 0));
        picks[1] =
            GetAffiliationGrowthStat(GetCharacterAffiliation(character, 1), RandomAverage(0, 1, 0));
        picks[2] =
            GetAffiliationGrowthStat(GetCharacterAffiliation(character, 2), RandomAverage(0, 1, 0));
        return 3;
    }
    if (GetCharacterAffiliation(character, 1) < 0) {
        if (GetCharacterAffiliation(character, 0) >= 0) {
            picks[0] = GetAffiliationGrowthStat(GetCharacterAffiliation(character, 0), 0);
            picks[1] = GetAffiliationGrowthStat(GetCharacterAffiliation(character, 0), 1);
            return 1;
        }
        return 0;
    }
    if (!(turn & 1)) {
        picks[0] = GetAffiliationGrowthStat(GetCharacterAffiliation(character, 0), 0);
        picks[1] = GetAffiliationGrowthStat(GetCharacterAffiliation(character, 0), 1);
        picks[2] =
            GetAffiliationGrowthStat(GetCharacterAffiliation(character, 1), RandomAverage(0, 1, 0));
        return 2;
    }
    picks[0] = GetAffiliationGrowthStat(GetCharacterAffiliation(character, 1), 0);
    picks[1] = GetAffiliationGrowthStat(GetCharacterAffiliation(character, 1), 1);
    picks[2] =
        GetAffiliationGrowthStat(GetCharacterAffiliation(character, 0), RandomAverage(0, 1, 0));
    return 2;
}

void DropTopStatPicks(CharacterCore* character, i16* picks) {
    i16 i;
    for (i = 0; i < AFFILIATION_COUNT; i++) {
        if (picks[i] >= 0) {
            i16 j;
            for (j = 0; j < STAT_FORTUNE; j++) {
                if (GetBaseStat(character, j) > GetBaseStat(character, picks[i])) {
                    break;
                }
            }
            if (j >= STAT_FORTUNE && RandomAverage(0, 3, 0) == 0) {
                picks[i] = -1;
            }
        }
    }
}

u32 TrainingThreshold(i16 level) {
    i32 n;
    if (level < 0) {
        n = TRAINING_THRESHOLD_NEGATIVE_LEVEL_INDEX;
    } else if (level > TRAINING_THRESHOLD_LEVEL_CUTOFF) {
        n = TRAINING_THRESHOLD_HIGH_LEVEL_INDEX;
    } else {
        n = level - TRAINING_THRESHOLD_LEVEL_ORIGIN;
    }
    return n * n * TRAINING_THRESHOLD_QUADRATIC_MULTIPLIER + TRAINING_THRESHOLD_BASE_POINTS;
}

u32 AddTrainingPointsRaw(CharacterCore* character, i16 kind, u32 amount) {
    u32* points = &GetTrainingPoints(character, kind);
    u32 limit;
    amount += *points;
    limit = TrainingThreshold(TRAINING_POINT_CAP_LEVEL);
    amount = min(limit, amount);
    *points = amount;
    return amount;
}

u32 AddTrainingPoints(CharacterCore* character, i16 kind, i16 amount) {
    if (kind >= 0 && kind < BATTLE_GROUP_COUNT) {
        return AddTrainingPointsRaw(character, kind, amount);
    }
}

#define RaiseTrainedLevel(level, points, raised)                                                   \
    do {                                                                                           \
        while (TrainingThreshold((level) + 1) <= (points)) {                                       \
            (level)++;                                                                             \
            (raised)++;                                                                            \
        }                                                                                          \
    } while (0)

i16 ApplyTraining(CharacterCore* character, i16 kind) {
    i16 raised = 0;
    switch (kind) {
        case BATTLE_GROUP_WEAPON:
            RaiseTrainedLevel(
                GetBattleStatBase(character, BATTLE_STAT_WEAPON_LEVEL),
                GetTrainingPoints(character, BATTLE_GROUP_WEAPON),
                raised
            );
            break;
        case BATTLE_GROUP_GUN:
            RaiseTrainedLevel(
                GetBattleStatBase(character, BATTLE_STAT_GUN_LEVEL),
                GetTrainingPoints(character, BATTLE_GROUP_GUN),
                raised
            );
            break;
        case BATTLE_GROUP_MAGIC:
            RaiseTrainedLevel(
                GetBattleStatBase(character, BATTLE_STAT_MAGIC_LEVEL),
                GetTrainingPoints(character, BATTLE_GROUP_MAGIC),
                raised
            );
            break;
        case BATTLE_GROUP_DEMON_INTERACTION:
            RaiseTrainedLevel(
                GetBattleStatBase(character, BATTLE_STAT_DEMON_INTERACTION_LEVEL),
                GetTrainingPoints(character, BATTLE_GROUP_DEMON_INTERACTION),
                raised
            );
            break;
    }
    return raised;
}

void NormalizeAffiliations(CharacterCore* character) {
    i16 i;
    i16 j;
    for (i = 0; i < AFFILIATION_COUNT; i++) {
        if (GetCharacterAffiliation(character, i) > BATTLE_GROUP_COUNT - 1
            || GetCharacterAffiliation(character, i) < 0) {
            SetCharacterAffiliation(character, i, AFFILIATION_NONE);
        }
    }
    for (i = AFFILIATION_COUNT - 1; i > 0; i--) {
        if (GetCharacterAffiliation(character, i) != AFFILIATION_NONE) {
            for (j = i - 1; j >= 0; j--) {
                if (GetCharacterAffiliation(character, i)
                    == GetCharacterAffiliation(character, j)) {
                    SetCharacterAffiliation(character, i, AFFILIATION_NONE);
                }
            }
        }
    }
    for (i = 0; i < AFFILIATION_COUNT - 1; i++) {
        if (GetCharacterAffiliation(character, i) < 0) {
            for (j = 0; i + j + 1 < AFFILIATION_COUNT; j++) {
                SetCharacterAffiliation(
                    character,
                    i + j,
                    GetCharacterAffiliation(character, i + j + 1)
                );
            }
            SetCharacterAffiliation(character, i + j, AFFILIATION_NONE);
        }
    }
}

void RaiseAffiliationLevels(CharacterCore* character) {
    if (GetCharacterAffiliation(character, 0) >= 0) {
        ApplyTraining(character, GetCharacterAffiliation(character, 0));
    }
    if (GetCharacterAffiliation(character, 1) >= 0) {
        ApplyTraining(character, GetCharacterAffiliation(character, 1));
    }
    if (GetCharacterAffiliation(character, 2) >= 0) {
        ApplyTraining(character, GetCharacterAffiliation(character, 2));
    }
}

i32 GetCellTrapDamage(ExitCell* cell, i16 maxHp) {
    i32 damage = 0;
    i16 percent;
    switch (cell->head.code) {
        case CELL_CHUTE:
            SetPendingSound(0x6b);
            if (cell->secondaryDamagePercent < 1) {
                return 0;
            }
            percent = RandomAverage(1, cell->secondaryDamagePercent, 1);
            break;
        case CELL_DAMAGE_TRAP:
            if (cell->trap.damagePercent < 1) {
                return 0;
            }
            percent = RandomAverage(1, cell->trap.damagePercent, 1);
            break;
        case CELL_ALIGNMENT_TRAP_FIRST:
        case 0x69:
        case 0x6a:
        case 0x6b:
        case CELL_ALIGNMENT_TRAP_CHAOS_LAW:
        case CELL_ALIGNMENT_TRAP_CHAOS_NEUTRAL:
        case CELL_ALIGNMENT_TRAP_ALL:
            if (cell->disableFlag[1] < 1) {
                return 0;
            }
            percent = RandomAverage(1, cell->disableFlag[1], 1);
            break;
        default:
            goto done;
    }
    damage = maxHp * percent;
done:
    return damage / 100;
}

void RunCellTrap(i16 mode, i16 x, i16 y) {
    MapCell cell;
    CharacterCore* member;
    i32 damage;
    i16 hp;
    u8 alignmentMask;
    if (mode && CopyExitAt(x, y, &cell.exit)) {
        for (mode = 0; mode < PARTY_SIZE; mode++) {
            member = GetPartyCharacter(mode);
            if (member) {
                damage = GetCellTrapDamage(&cell.exit, member->pools.hp.max);
                hp = member->pools.hp.cur;
                if (cell.exit.head.code >= CELL_ALIGNMENT_TRAP_FIRST
                    && cell.exit.head.code <= CELL_ALIGNMENT_TRAP_LAST) {
                    alignmentMask = CELL_TRAP_AFFECTS_CHAOS;
                    alignmentMask >>= GetAlignmentClassB(member) + 1;
                    if (!(cell.exit.trap.alignmentMask & alignmentMask)) {
                        continue;
                    }
                }
                ChangePool(GetCharacterHpPool(member), -damage);
                if (hp && !member->pools.hp.cur) {
                    ApplyEmptyPools(member);
                }
            }
        }
        if (cell.exit.head.code == CELL_CHUTE) {
            PlaySoundEffect(0x57);
        } else {
            PlaySoundEffect(0x60);
        }
        FlushStatusRedraw(true);
    }
}

i16 g_panelClickY;

i16 g_panelClickX;

void SetPanelSilent(i16 silent) {
    s_panelSilent = silent;
}

b16 IsPanelActive(i16 value) {
    return s_activePanel != NULL;
}

Panel* ExchangeActivePanel(Panel* panel) {
    Panel* old = s_activePanel;
    s_activePanel = panel;
    return old;
}

b16 CheckPanelLeftClick(Panel* panel) {
    panel->input.rightClick = false;
    g_panelClickX = g_mouseLeftClickX;
    g_panelClickY = g_mouseLeftClickY;
    if (!g_mouseLeftClick) {
        if (!(panel->flags & PANEL_HELD_BUTTON_INPUT)) {
            return false;
        }
        if (!(g_mousePosition.buttons & MOUSE_LEFT_DOWN)) {
            return false;
        }
        g_panelClickX = g_mousePosition.x;
        g_panelClickY = g_mousePosition.y;
    }
    return true;
}

b16 CheckPanelRightClick(Panel* panel) {
    if (!(panel->flags & PANEL_ALLOW_RIGHT_CLICK)) {
        return false;
    }
    if (panel->flags & PANEL_IGNORE_RIGHT_CLICK) {
        return false;
    }
    g_panelClickX = g_mouseRightClickX;
    g_panelClickY = g_mouseRightClickY;
    if (!g_mouseRightClick) {
        if (!(panel->flags & PANEL_HELD_BUTTON_INPUT)) {
            return false;
        }
        if (!(g_mousePosition.buttons & MOUSE_RIGHT_DOWN)) {
            return false;
        }
        g_panelClickX = g_mousePosition.x;
        g_panelClickY = g_mousePosition.y;
    }
    panel->input.rightClick = true;
    return true;
}

i16 FindPanelRowAt(Panel* panel, i16 x, i16 y) {
    i16 i;
    u16 flags;
    if (panel->flags & (PANEL_HIDDEN | PANEL_INPUT_DISABLED | PANEL_SKIP_HIT_TEST)) {
        return -1;
    }
    for (i = 0; i < GetPanelRowCount(panel); i++) {
        flags = GetPanelRow(panel, i)->flags;
        if (flags & (PANEL_HIDDEN | PANEL_INPUT_DISABLED | PANEL_SKIP_HIT_TEST)) {
            continue;
        }
        if (WasPanelRightClicked(panel) && (flags & PANEL_IGNORE_RIGHT_CLICK)) {
            continue;
        }
        if (HitTestPanelRow(panel, GetPanelRowId(GetPanelRow(panel, i)), x, y, flags) > 0) {
            return i;
        }
    }
    return -1;
}

i16 RunPanelRow(Panel* panel, i16 row, i16 op) {
    if (!(panel->flags & PANEL_HANDLER_LOCKED)
        && !(GetPanelRow(panel, row)->flags & PANEL_HANDLER_LOCKED)) {
        row = GetPanelRow(panel, row)->handler(GetPanelRow(panel, row), row, op);
    }
    return row;
}

i16 ClickPanel(Panel* panel) {
    i16 row;
    s_activePanel = panel;
    row = FindPanelRowAt(panel, g_panelClickX, g_panelClickY);
    if (row == -1) {
        s_activePanel = NULL;
        return row;
    }
    if (!s_panelSilent) {
        PlaySoundEffect(1);
    }
    row = RunPanelRow(panel, row, BIT_CHANGE_TOGGLE);
    s_activePanel = NULL;
    return row;
}

i16 PollPanel(Panel* panel) {
    s_activePanel = panel;
    if (!CheckPanelLeftClick(panel) && !CheckPanelRightClick(panel)) {
        s_activePanel = NULL;
        return -1;
    }
    return ClickPanel(panel);
}

i16 ApplyRowCheck(PanelRow* row, i16 value, i16 op) {
    i16 result = false;
    switch (op) {
        case BIT_CHANGE_TOGGLE:
            g_mouseLeftClick = MOUSE_CLICK_NONE;
            result = ToggleFlagBits(&row->flags, PANEL_ROW_CHECKED);
            break;
        case BIT_CHANGE_CLEAR:
            ClearPanelRowCheck(row);
            break;
        case BIT_CHANGE_SET:
            SetFlagBits(&row->flags, PANEL_ROW_CHECKED);
            result = true;
            break;
    }
    return result;
}

static __inline i32 GetAutomapAreaHandle(i16 area) {
    return s_areas[area];
}

static __inline void EnsureAutomapStore(void) {
    if (s_areas == NULL) {
        memset(s_areaStore, 0, sizeof(s_areaStore));
        s_areas = s_areaStore;
    }
}

#define CreateAutomapAreaTable(handle, slot, count)                                                \
    do {                                                                                           \
        (handle) = CreateArrayHandle(GetAutomapLevelTableSize(count), 1);                          \
        *(slot) = (handle);                                                                        \
    } while (0)

void InitAutomap(void) {
    s_levelBitmap = &s_levelBuffer;
    EnsureAutomapStore();
}

void AllocAutomapLevels(void) {
    i16 area;
    i16 count;
    i32* slot;
    i32 levels;
    i16 level;
    MapCoord size;
    i16 bytes;
    i32 bitmap;
    AutomapBitmap* data;
    EnsureAutomapStore();
    area = GetCurrentArea();
    count = GetAreaLevelCount();
    slot = &s_areas[area];
    levels = *slot;
    if (levels == HANDLE_NONE) {
        CreateAutomapAreaTable(levels, slot, count);
        ((AutomapLevels*)HandleWritePtr(levels))->header.count = count;
    }
    for (level = 0; level < count; level++) {
        if (GetAutomapLevelHandle(HandleReadPtr(levels), level) == HANDLE_NONE) {
            size = GetAreaSize(level);
            bytes = ((i16)(size.x * size.y) + 7) / 8;
            bitmap = CreateArrayHandle(bytes + sizeof(AutomapBitmapHeader), 1);
            SetAutomapLevelHandle(HandleWritePtr(levels), level, bitmap);
            data = HandleWritePtr(bitmap);
            data->header.width = size.x;
            data->header.size = bytes;
            data->header.height = size.y;
        }
    }
}

void FreeAutomap(void) {
    i16 i;
    i32 levels;
    i16 count;
    i16 k;
    if (s_areas == NULL) {
        return;
    }
    for (i = 0; i < MAP_AREA_COUNT; i++) {
        levels = GetAutomapAreaHandle(i);
        if (levels != HANDLE_NONE) {
            count = GetAutomapLevelCount(HandleReadPtr(levels));
            for (k = 0; k < count; k++) {
                FreeHandle(GetAutomapLevelHandle(HandleReadPtr(levels), k));
            }
            FreeHandle(levels);
        }
    }
    s_areas = NULL;
}

void StoreAutomapLevel(void) {
    AutomapLevels* levels;
    AutomapBitmap* data;
    i32 bitmap;
    u16 size;
    if (s_levelArea >= 0 && s_levelIndex >= 0 && s_areas != NULL
        && GetAutomapAreaHandle(s_levelArea) != HANDLE_NONE) {
        levels = HandleReadPtr(GetAutomapAreaHandle(s_levelArea));
        if (GetAutomapLevelCount(levels) > s_levelIndex) {
            bitmap = GetAutomapLevelHandle(levels, s_levelIndex);
            if (bitmap != HANDLE_NONE) {
                size = GetAutomapBitmapSize(&s_levelBitmap->header);
                data = HandleWritePtr(bitmap);
                memmove(data, s_levelBitmap, size);
            }
        }
    }
    s_levelIndex = s_levelArea = -1;
}

void LoadAutomapLevel(i16 area, i16 level) {
    AutomapLevels* levels;
    i32 bitmap;
    AutomapBitmap* data;
    if (s_levelArea == area && s_levelIndex == level) {
        return;
    }
    StoreAutomapLevel();
    if (s_areas == NULL || GetAutomapAreaHandle(area) == HANDLE_NONE) {
        return;
    }
    levels = HandleReadPtr(GetAutomapAreaHandle(area));
    if (GetAutomapLevelCount(levels) <= level) {
        return;
    }
    bitmap = GetAutomapLevelHandle(levels, level);
    if (bitmap == HANDLE_NONE) {
        return;
    }
    data = HandleReadPtr(bitmap);
    memmove(s_levelBitmap, data, GetAutomapBitmapSize(&data->header));
    s_levelArea = area;
    s_levelIndex = level;
}

void MarkAutomapCell(i16 area, i16 level, i16 x, i16 y) {
    if (s_levelArea == area && s_levelIndex == level) {
        SetBit(s_levelBitmap->bits, AutomapCellIndex(s_levelBitmap, x, y));
    }
}

i16 IsAutomapCellHidden(i16 x, i16 y, i16 area, i16 level) {
    AutomapLevels* levels;
    AutomapBitmap* data;
    i32 bitmap;
    u8* bits;
    i16 index;
    if (s_levelArea == area && s_levelIndex == level) {
        return TestBit(s_levelBitmap->bits, AutomapCellIndex(s_levelBitmap, x, y)) != true
                   ? AUTOMAP_CELL_HIDDEN
                   : 0;
    } else {
        if (s_areas == NULL) {
            return AUTOMAP_CELL_HIDDEN;
        }
        if (GetAutomapAreaHandle(area) == HANDLE_NONE) {
            return AUTOMAP_CELL_HIDDEN;
        }
        levels = HandleReadPtr(GetAutomapAreaHandle(area));
        if (GetAutomapLevelCount(levels) <= level) {
            return AUTOMAP_CELL_HIDDEN;
        }
        bitmap = GetAutomapLevelHandle(levels, level);
        if (bitmap == HANDLE_NONE) {
            return AUTOMAP_CELL_HIDDEN;
        }
        data = HandleReadPtr(bitmap);
        if (x >= data->header.width) {
            x %= data->header.width;
        }
        if (y >= data->header.height) {
            y %= data->header.height;
        }
        bits = data->bits;
        index = AutomapCellIndex(data, x, y);
    }
    return TestBit(bits, index) != true ? AUTOMAP_CELL_HIDDEN : 0;
}

void RotateAutomapRegion(
    i16 x,
    i16 y,
    i16 direction,
    i16* left,
    i16* top,
    i16* width,
    i16* height
) {
    i16 oldWidth;
    switch (direction) {
        case VIEW_NORTH:
            *left = -x;
            *top = -y;
            break;
        case VIEW_EAST:
            *left = -y;
            *top = x - *width + 1;
            oldWidth = *width;
            *width = *height;
            *height = oldWidth;
            break;
        case VIEW_SOUTH:
            *left = x - *width + 1;
            *top = y - *height + 1;
            break;
        case VIEW_WEST:
            *left = y - *height + 1;
            *top = -x;
            oldWidth = *width;
            *width = *height;
            *height = oldWidth;
            break;
    }
}

void DrawAutomapMark(i16 mark, i16 x, i16 y) {
    if (s_mapActive && !IsLevelMapRevealed()) {
        if (IsAutomapCellHidden(x, y, s_mapPosition.area, s_mapPosition.level)) {
            return;
        }
    }
    TransformAutomapPoint(&x, &y);
    if (x >= 0 && x < s_mapWidth && y >= 0 && y < s_mapHeight) {
        DrawPlaneMapMark(mark, x, y, s_mapPlane);
    }
}

void TransformAutomapPoint(i16* x, i16* y) {
    i16 oldX;
    switch (s_mapDirection) {
        case VIEW_NORTH:
            *x -= s_mapOriginX;
            *y -= s_mapOriginY;
            break;
        case VIEW_EAST:
            oldX = *x;
            *x = *y - s_mapOriginY;
            *y = s_mapOriginX - oldX;
            break;
        case VIEW_SOUTH:
            *x = s_mapOriginX - *x;
            *y = s_mapOriginY - *y;
            break;
        case VIEW_WEST:
            oldX = *x;
            *x = s_mapOriginY - *y;
            *y = oldX - s_mapOriginX;
            break;
    }
}

void MarkMapCell(i16 kind, i16 x, i16 y) {
    if (s_mapActive && !IsLevelMapRevealed()) {
        if (IsAutomapCellHidden(x, y, s_mapPosition.area, s_mapPosition.level)) {
            return;
        }
    }
    TransformAutomapPoint(&x, &y);
    if (x >= 0 && x < s_mapWidth && y >= 0 && y < s_mapHeight) {
        if (g_party.field.pos.area == MAP_AREA_HATSUDAI && g_party.field.pos.level == 15) {
            if (!g_party.status.navigationFixed && (g_party.field.pos.direction & 1)) {
                x += 3;
                y += 2;
            } else {
                x += 2;
                y += 3;
            }
        }
        DrawMapMark(kind, x, y);
    }
}

b16 RunAutomapState(void) {
    i16 savedState;
    i16 input;
    if (TestModeFlags(MODE_WORLD_MAP)) {
        ReturnFromGameState();
        return false;
    }
    SetLayersRenderMode();
    switch (GetGamePhase()) {
        case AUTOMAP_PHASE_OPEN:
            NextGamePhase();
            s_mapActive = true;
            RestoreDrawState(SaveDrawState());
            s_mapPosition = g_party.field.pos;
            s_mapPlane = CreateTextPlane(31, 0);
            s_mapPanel = CreateKindPanel(s_mapPanel, IDB_BITMAP61, 4, 31);
            if (g_party.status.automapFixed) {
                s_mapPosition.direction = VIEW_NORTH;
            }
            s_mapDetail = AUTOMAP_DETAIL_NONE;
            if (!IsEventFlagSet(EVENT_FLAG_BANK_OWNED, OWNED_MAPPING_AMS)) {
                s_mapDetail = AUTOMAP_DETAIL_NPCS;
            }
            if (s_mapDetail < AUTOMAP_DETAIL_BASIC) {
                SetGamePhase(AUTOMAP_PHASE_CLOSE);
            }
            break;
        case AUTOMAP_PHASE_DRAW:
            NextGamePhase();
            savedState = SaveDrawState();
            DrawAutomapViewport(s_mapPosition);
            UpdateAutomapScrollPanel();
            RestoreDrawState(savedState);
            break;
        case AUTOMAP_PHASE_SCROLL:
            input = RunPanelInput(s_mapPanel);
            if (input == PANEL_INPUT_CANCELLED) {
                NextGamePhase();
            } else if (input != PANEL_INPUT_NONE) {
                savedState = SaveDrawState();
                switch (input) {
                    case AUTOMAP_SCROLL_UP:
                        ScrollPlaneMapDown(s_mapPlane);
                        OffsetMapCoord(&s_mapOriginX, &s_mapOriginY, s_mapDirection, 0, -1);
                        DrawAutomapRegion(s_mapOriginX, s_mapOriginY, s_mapWidth, 1, 0, 0);
                        break;
                    case AUTOMAP_SCROLL_RIGHT:
                        ScrollPlaneMapLeft(s_mapPlane);
                        OffsetMapCoord(&s_mapOriginX, &s_mapOriginY, s_mapDirection, 1, 0);
                        DrawAutomapRegion(
                            s_mapOriginX,
                            s_mapOriginY,
                            1,
                            s_mapHeight,
                            s_mapWidth - 1,
                            0
                        );
                        break;
                    case AUTOMAP_SCROLL_DOWN:
                        ScrollPlaneMapUp(s_mapPlane);
                        OffsetMapCoord(&s_mapOriginX, &s_mapOriginY, s_mapDirection, 0, 1);
                        DrawAutomapRegion(
                            s_mapOriginX,
                            s_mapOriginY,
                            s_mapWidth,
                            1,
                            0,
                            s_mapHeight - 1
                        );
                        break;
                    case AUTOMAP_SCROLL_LEFT:
                        ScrollPlaneMapRight(s_mapPlane);
                        OffsetMapCoord(&s_mapOriginX, &s_mapOriginY, s_mapDirection, -1, 0);
                        DrawAutomapRegion(s_mapOriginX, s_mapOriginY, 1, s_mapHeight, 0, 0);
                        break;
                }
                UpdateAutomapScrollPanel();
                RestoreDrawState(savedState);
            }
            break;
        case AUTOMAP_PHASE_CLOSE:
            CloseTextWindow(s_mapPlane);
            s_mapPanel = ReleasePanel(s_mapPanel, true);
            RequestFieldRefresh();
            RunFieldPanelRowAndChangeFlags(
                FIELD_PANEL_ROW_MAPPING,
                BIT_CHANGE_CLEAR,
                PANEL_FLAGS_NONE,
                PANEL_FLAGS_NONE
            );
            ReturnFromGameState();
            s_mapActive = false;
            break;
    }
    return false;
}

void UpdateAutomapScrollPanel(void) {
    i16 width;
    i16 height;
    i16 blocked;
    ClearPanelChecksAgain(s_mapPanel);
    GetMapSize(&width, &height);
    blocked = AUTOMAP_BLOCK_NONE;
    switch (s_mapDirection) {
        case VIEW_NORTH:
            if (s_mapOriginX == 0) {
                blocked |= AUTOMAP_BLOCK_LEFT;
            }
            if (s_mapOriginX + s_mapWidth >= width) {
                blocked |= AUTOMAP_BLOCK_RIGHT;
            }
            if (s_mapOriginY == 0) {
                blocked |= AUTOMAP_BLOCK_UP;
            }
            if (s_mapOriginY + s_mapHeight >= height) {
                blocked |= AUTOMAP_BLOCK_DOWN;
            }
            break;
        case VIEW_EAST:
            if (s_mapOriginY == 0) {
                blocked |= AUTOMAP_BLOCK_LEFT;
            }
            if (s_mapOriginY + s_mapWidth >= height) {
                blocked |= AUTOMAP_BLOCK_RIGHT;
            }
            if (s_mapOriginX == width - 1) {
                blocked |= AUTOMAP_BLOCK_UP;
            }
            if (s_mapOriginX - s_mapHeight < 0) {
                blocked |= AUTOMAP_BLOCK_DOWN;
            }
            break;
        case VIEW_SOUTH:
            if (s_mapOriginX == width - 1) {
                blocked |= AUTOMAP_BLOCK_LEFT;
            }
            if (s_mapOriginX - s_mapWidth < 0) {
                blocked |= AUTOMAP_BLOCK_RIGHT;
            }
            if (s_mapOriginY == height - 1) {
                blocked |= AUTOMAP_BLOCK_UP;
            }
            if (s_mapOriginY - s_mapHeight < 0) {
                blocked |= AUTOMAP_BLOCK_DOWN;
            }
            break;
        case VIEW_WEST:
            if (s_mapOriginY == height - 1) {
                blocked |= AUTOMAP_BLOCK_LEFT;
            }
            if (s_mapOriginY - s_mapWidth < 0) {
                blocked |= AUTOMAP_BLOCK_RIGHT;
            }
            if (s_mapOriginX == 0) {
                blocked |= AUTOMAP_BLOCK_UP;
            }
            if (s_mapOriginX + s_mapHeight == width) {
                blocked |= AUTOMAP_BLOCK_DOWN;
            }
            break;
    }
    SetPanelRowFlags(s_mapPanel, AUTOMAP_SCROLL_LEFT, PANEL_HIDDEN, blocked & AUTOMAP_BLOCK_LEFT);
    SetPanelRowFlags(s_mapPanel, AUTOMAP_SCROLL_RIGHT, PANEL_HIDDEN, blocked & AUTOMAP_BLOCK_RIGHT);
    SetPanelRowFlags(s_mapPanel, AUTOMAP_SCROLL_UP, PANEL_HIDDEN, blocked & AUTOMAP_BLOCK_UP);
    SetPanelRowFlags(s_mapPanel, AUTOMAP_SCROLL_DOWN, PANEL_HIDDEN, blocked & AUTOMAP_BLOCK_DOWN);
    PaintPanel(s_mapPanel, s_mapPlane);
}

void DrawAutomapRegion(i16 x, i16 y, i16 width, i16 height, i16 across, i16 along) {
    i16 row;
    i16 column;
    i16 tile;
    MapCoord cell;
    OffsetMapCoord(&x, &y, s_mapDirection, across, along);
    for (row = 0; row < height; row++) {
        for (column = 0; column < width; column++) {
            cell.x = x;
            cell.y = y;
            cell = MoveMapCoord(cell, s_mapDirection, column, row);
            tile = GetRotatedWallAtOffset(cell.x, cell.y, s_mapDirection, 0, 0);
            tile = GetWallStopCode(tile, WALL_STOP_MOVEMENT);
            DrawAutomapTile(tile, cell.x, cell.y);
        }
    }
    IsCellBlocked(s_mapPosition.level, CELL_SCAN_DRAW_ICONS, 0, 0);
    if (s_mapPosition.level == g_party.field.pos.level) {
        DrawAutomapMark(
            TurnDirection(g_party.field.pos.direction, -s_mapDirection),
            g_party.field.pos.x,
            g_party.field.pos.y
        );
    }
}

void DrawAutomapTile(i16 tile, i16 x, i16 y) {
    i16 mapX = x;
    i16 mapY = y;
    if (s_mapActive) {
        TransformAutomapPoint(&x, &y);
        if (x >= 0 && x < s_mapWidth && y >= 0 && y < s_mapHeight) {
            if (!IsAutomapCellHidden(mapX, mapY, s_mapPosition.area, s_mapPosition.level)) {
                DrawPlaneMapTileLit(tile, x, y, s_mapPlane);
            } else if (IsLevelMapRevealed()) {
                DrawPlaneMapTile(tile, x, y, s_mapPlane);
            }
        }
    }
}

b16 DrawAutomapViewport(MapPosition position) {
    i16 width;
    i16 height;
    i16 left;
    i16 top;
    i16 viewWidth;
    i16 viewHeight;
    i16 x;
    i16 y;
    i16 direction;
    GetMapSize(&width, &height);
    x = position.x;
    y = position.y;
    direction = position.direction;
    RotateAutomapRegion(x, y, direction, &left, &top, &width, &height);
    if (width <= AUTOMAP_VIEW_WIDTH) {
        viewWidth = width;
    } else {
        viewWidth = AUTOMAP_VIEW_WIDTH;
        if (-left * 2 > AUTOMAP_VIEW_WIDTH) {
            left = -(AUTOMAP_VIEW_WIDTH / 2);
            switch (direction) {
                case VIEW_NORTH:
                    if (x + AUTOMAP_VIEW_WIDTH / 2 > width) {
                        left = width - x - AUTOMAP_VIEW_WIDTH;
                    }
                    break;
                case VIEW_EAST:
                    if (y + AUTOMAP_VIEW_WIDTH / 2 > width) {
                        left = width - y - AUTOMAP_VIEW_WIDTH;
                    }
                    break;
                case VIEW_SOUTH:
                    if (x - (AUTOMAP_VIEW_WIDTH / 2 - 1) < 0) {
                        left = x - (AUTOMAP_VIEW_WIDTH - 1);
                    }
                    break;
                case VIEW_WEST:
                    if (y - (AUTOMAP_VIEW_WIDTH / 2 - 1) < 0) {
                        left = y - (AUTOMAP_VIEW_WIDTH - 1);
                    }
                    break;
            }
        }
    }
    if (height <= AUTOMAP_VIEW_HEIGHT) {
        viewHeight = height;
    } else {
        viewHeight = AUTOMAP_VIEW_HEIGHT;
        if (-top * 2 > AUTOMAP_VIEW_HEIGHT) {
            top = -(AUTOMAP_VIEW_HEIGHT / 2);
            switch (direction) {
                case VIEW_NORTH:
                    if (y + AUTOMAP_VIEW_HEIGHT / 2 > height) {
                        top = height - y - AUTOMAP_VIEW_HEIGHT;
                    }
                    break;
                case VIEW_EAST:
                    if (x - (AUTOMAP_VIEW_HEIGHT / 2 - 1) < 0) {
                        top = x - (AUTOMAP_VIEW_HEIGHT - 1);
                    }
                    break;
                case VIEW_SOUTH:
                    if (y - (AUTOMAP_VIEW_HEIGHT / 2 - 1) < 0) {
                        top = y - (AUTOMAP_VIEW_HEIGHT - 1);
                    }
                    break;
                case VIEW_WEST:
                    if (x + AUTOMAP_VIEW_HEIGHT / 2 > height) {
                        top = height - x - AUTOMAP_VIEW_HEIGHT;
                    }
                    break;
            }
        }
    }
    s_mapDirection = direction;
    s_mapWidth = viewWidth;
    s_mapHeight = viewHeight;
    s_mapOriginX = x;
    s_mapOriginY = y;
    OffsetMapCoord(&s_mapOriginX, &s_mapOriginY, direction, left, top);
    DrawAutomapRegion(s_mapOriginX, s_mapOriginY, viewWidth, viewHeight, 0, 0);
    return false;
}

void DrawMapOverlay(MapPosition position) {
    i16 width, height;
    i16 left, top;
    i16 viewWidth, viewHeight;
    i16 x, y, direction;
    i16 screenX;
    i16 screenY;
    i16 row, column;
    i16 tile;
    i16 edge;
    MapCoord cell;
    if (TestModeFlags(MODE_WORLD_MAP)) {
        return;
    }
    ClearLayerSurface(SCREEN_LAYER_AUTOMAP);
    if (g_party.status.navigationFixed) {
        position.direction = VIEW_NORTH;
    }
    s_mapDetail = AUTOMAP_DETAIL_NONE;
    if (!IsEventFlagSet(EVENT_FLAG_BANK_OWNED, OWNED_AMS_V1_0)) {
        s_mapDetail = AUTOMAP_DETAIL_BASIC;
    }
    if (!IsEventFlagSet(EVENT_FLAG_BANK_OWNED, OWNED_AMS_V2_0)) {
        s_mapDetail = AUTOMAP_DETAIL_NPCS;
    }
    if (!IsEventFlagSet(EVENT_FLAG_BANK_OWNED, OWNED_AMS_OBJECT_MAPPING)) {
        s_mapDetail = AUTOMAP_DETAIL_OBJECTS;
    }
    if (s_mapDetail < AUTOMAP_DETAIL_BASIC) {
        return;
    }
    if (IsDarkCell(g_party.field.pos.x, g_party.field.pos.y)) {
        return;
    }
    GetMapSize(&width, &height);
    x = position.x;
    y = position.y;
    direction = position.direction;
    RotateAutomapRegion(x, y, direction, &left, &top, &width, &height);
    if (width <= MAP_OVERLAY_SIZE) {
        viewWidth = width;
        screenX = MAP_OVERLAY_X + MAP_OVERLAY_SIZE - width;
    } else {
        screenX = MAP_OVERLAY_X;
        viewWidth = MAP_OVERLAY_SIZE;
        if (-left * 2 > MAP_OVERLAY_SIZE) {
            left = -(MAP_OVERLAY_SIZE / 2);
            switch (position.direction) {
                case VIEW_NORTH:
                    if (position.x + MAP_OVERLAY_SIZE / 2 + 1 > width) {
                        left = width - x - MAP_OVERLAY_SIZE;
                    }
                    break;
                case VIEW_EAST:
                    if (position.y + MAP_OVERLAY_SIZE / 2 + 1 > width) {
                        left = width - y - MAP_OVERLAY_SIZE;
                    }
                    break;
                case VIEW_SOUTH:
                    edge = x - MAP_OVERLAY_SIZE / 2;
                    if (edge < 0) {
                        left = x - (MAP_OVERLAY_SIZE - 1);
                    }
                    break;
                case VIEW_WEST:
                    edge = y - MAP_OVERLAY_SIZE / 2;
                    if (edge < 0) {
                        left = y - (MAP_OVERLAY_SIZE - 1);
                    }
                    break;
            }
        }
    }
    if (height <= MAP_OVERLAY_SIZE) {
        viewHeight = height;
        screenY = MAP_OVERLAY_Y + MAP_OVERLAY_SIZE - height;
    } else {
        screenY = MAP_OVERLAY_Y;
        viewHeight = MAP_OVERLAY_SIZE;
        edge = -top * 2;
        if (edge > MAP_OVERLAY_SIZE) {
            top = -(MAP_OVERLAY_SIZE / 2);
            switch (position.direction) {
                case VIEW_NORTH:
                    if (position.y + MAP_OVERLAY_SIZE / 2 + 1 > height) {
                        top = height - y - MAP_OVERLAY_SIZE;
                    }
                    break;
                case VIEW_EAST:
                    edge = x - MAP_OVERLAY_SIZE / 2;
                    if (edge < 0) {
                        top = x - (MAP_OVERLAY_SIZE - 1);
                    }
                    break;
                case VIEW_SOUTH:
                    edge = y - MAP_OVERLAY_SIZE / 2;
                    if (edge < 0) {
                        top = y - (MAP_OVERLAY_SIZE - 1);
                    }
                    break;
                case VIEW_WEST:
                    if (position.x + MAP_OVERLAY_SIZE / 2 + 1 > height) {
                        top = height - x - MAP_OVERLAY_SIZE;
                    }
                    break;
            }
        }
    }
    s_mapDirection = position.direction;
    s_mapWidth = viewWidth;
    s_mapHeight = viewHeight;
    s_mapScreenX = screenX;
    s_mapScreenY = screenY * 8;
    s_mapOriginX = position.x;
    s_mapOriginY = position.y;
    OffsetMapCoord(&s_mapOriginX, &s_mapOriginY, direction, left, top);
    for (row = 0; row < viewHeight; row++) {
        for (column = 0; column < viewWidth; column++) {
            cell.x = position.x;
            cell.y = position.y;
            cell = MoveMapCoord(cell, direction, column + left, row + top);
            tile =
                GetRotatedWallAtOffset(position.x, position.y, direction, column + left, row + top);
            tile = GetWallStopCode(tile, WALL_STOP_GEOMETRY);
            DrawMapOverlayTile(tile, cell.x, cell.y);
        }
    }
    IsCellBlocked(g_party.field.pos.level, CELL_SCAN_DRAW_ICONS, 0, 0);
    if (s_mapDetail >= AUTOMAP_DETAIL_NPCS) {
        MarkAreaNpcs();
    }
    if (s_mapDetail >= AUTOMAP_DETAIL_OBJECTS) {
        MarkObjectsOnMap();
    }
    MarkMapCell(
        TurnDirection(g_party.field.pos.direction, -direction),
        g_party.field.pos.x,
        g_party.field.pos.y
    );
}

void DrawMapOverlayTile(i16 tile, i16 x, i16 y) {
    if (s_mapActive && !IsLevelMapRevealed()) {
        if (IsAutomapCellHidden(x, y, s_mapPosition.area, s_mapPosition.level)) {
            return;
        }
    }
    TransformAutomapPoint(&x, &y);
    if (x >= 0 && x < s_mapWidth && y >= 0 && y < s_mapHeight) {
        if (g_party.field.pos.area == MAP_AREA_HATSUDAI && g_party.field.pos.level == 15) {
            if (!g_party.status.navigationFixed && (g_party.field.pos.direction & 1)) {
                x += 3;
                y += 2;
            } else {
                x += 2;
                y += 3;
            }
        }
        DrawMapTile(tile, x, y);
    }
}

b16 IsCellInView(i16 x, i16 y) {
    TransformAutomapPoint(&x, &y);
    if (x >= 0 && x < s_mapWidth && y >= 0 && y < s_mapHeight) {
        return true;
    }
    return false;
}

void DrawAutomapCellIcon(u8 code, i16 x, i16 y) {
    i16 index = 0;
    while (s_mapIcons[index].code < code) {
        index++;
    }
    if (s_mapIcons[index].code == code && s_mapDetail >= s_mapIcons[index].detail) {
        if (GetRenderMode() == RENDER_MODE_LAYERS) {
            DrawAutomapMark(s_mapIcons[index].mark, x, y);
        } else {
            MarkMapCell(s_mapIcons[index].mark, x, y);
        }
    }
}

i16 WriteAutomapAreas(FILE* fp) {
    i16 errors = 0;
    i16 area;
    i16 level;
    i16 count;
    i16 bytes;
    i32 handle;
    i32 bitmap;
    AutomapLevels* levels;
    AutomapBitmap* data;
    memset(g_scratchBuffer, 0, 256);
    if (!s_areas) {
        for (area = 0; area < 4; area++) {
            errors += 256 - fwrite(g_scratchBuffer, 1, 256, fp);
        }
        return errors;
    }
    StoreAutomapLevel();
    errors = MAP_AREA_COUNT - fwrite(s_areas, 4, MAP_AREA_COUNT, fp);
    for (area = 0; area < MAP_AREA_COUNT; area++) {
        handle = GetAutomapAreaHandle(area);
        if (handle) {
            levels = HandleReadPtr(handle);
            count = GetAutomapLevelCount(levels);
            bytes = GetAutomapLevelTableSize(count);
            errors += bytes - fwrite(levels, 1, bytes, fp);
            for (level = 0; level < count; level++) {
                levels = HandleReadPtr(handle);
                bitmap = GetAutomapLevelHandle(levels, level);
                if (bitmap) {
                    data = HandleReadPtr(bitmap);
                    bytes = GetAutomapBitmapSize(&data->header);
                    errors += bytes - fwrite(data, 1, bytes, fp);
                }
            }
        }
    }
    LoadAutomapLevel(g_party.field.pos.area, g_party.field.pos.level);
    return errors;
}

i16 LoadAutomapAreas(FILE* fp) {
    i16 errors = MAP_AREA_COUNT;
    i16 area;
    StoreAutomapLevel();
    FreeAutomap();
    EnsureAutomapStore();
    errors -= fread(s_areas, 4, MAP_AREA_COUNT, fp);
    if (errors) {
        return errors;
    }
    for (area = 0; area < MAP_AREA_COUNT; area++) {
        if (GetAutomapAreaHandle(area)) {
            i16 level;
            i16 count;
            i32 handle;
            AutomapLevelHeader levelHeader;
            AutomapLevels* levels;
            errors += 1 - fread(&levelHeader, 4, 1, fp);
            count = levelHeader.count;
            CreateAutomapAreaTable(handle, &s_areas[area], count);
            levels = HandleWritePtr(handle);
            levels->header = levelHeader;
            errors += count - fread(levels->levels, 4, count, fp);
            for (level = 0; level < count; level++) {
                levels = HandleWritePtr(handle);
                if (GetAutomapLevelHandle(levels, level)) {
                    i16 bytes;
                    i32 bitmap;
                    AutomapBitmapHeader bitmapHeader;
                    AutomapBitmap* data;
                    errors += 1 - fread(&bitmapHeader, 8, 1, fp);
                    bitmap = CreateArrayHandle(GetAutomapBitmapSize(&bitmapHeader), 1);
                    data = HandleWritePtr(bitmap);
                    data->header = bitmapHeader;
                    bytes = data->header.size;
                    errors += bytes - fread(data->bits, 1, bytes, fp);
                    levels = HandleWritePtr(handle);
                    SetAutomapLevelHandle(levels, level, bitmap);
                }
            }
        }
    }
    return errors;
}

void DrawFieldView(void) {
    DrawMapOverlay(g_party.field.pos);
}

i16 SetInfoBarLayout(i16 layout) {
    i16 previous = s_nextLayout;
    s_nextLayout = layout;
    return previous;
}

void DrawMoneyCounters(i16 mode) {
    DrawMoneyCounter(mode, 8, RosterMemberAt(ROSTER_LEADER)->core.magnetite, 0);
    s_shownMagnetite = RosterMemberAt(ROSTER_LEADER)->core.magnetite;
    DrawMoneyCounter(mode, 11, RosterMemberAt(ROSTER_LEADER)->core.macca, 1);
    s_shownMacca = RosterMemberAt(ROSTER_LEADER)->core.macca;
}

void DrawMoneyCounter(i16 mode, i16 row, i32 value, i16 currency) {
    i32 attr = 0xffffb400;
    if (!currency) {
        DrawLayerText(
            SCREEN_LAYER_CURRENCY,
            8,
            8,
            "       ",
            TEXT_ATTR_OPAQUE | TEXT_ATTR_FLAG1 | TEXT_ATTR_HALF_WIDTH
                | TEXT_ATTR(TEXT_COLOR_WHITE, TEXT_COLOR_BLACK, TEXT_COLOR_BLACK)
        );
        if (value < 1) {
            attr = 0xffffb500;
        }
        sprintf(g_scratchBuffer, "%7ld", value);
        DrawLayerText(SCREEN_LAYER_CURRENCY, 8, 8, g_scratchBuffer, attr);
        DrawLayerText(SCREEN_LAYER_CURRENCY, 72, 8, "MAG", attr);
    } else {
        DrawLayerText(
            SCREEN_LAYER_CURRENCY,
            40,
            32,
            "       ",
            TEXT_ATTR_OPAQUE | TEXT_ATTR_FLAG1 | TEXT_ATTR_HALF_WIDTH
                | TEXT_ATTR(TEXT_COLOR_WHITE, TEXT_COLOR_BLACK, TEXT_COLOR_BLACK)
        );
        if (value < 1) {
            attr = 0xffffb500;
        }
        sprintf(g_scratchBuffer, "%7ld", value);
        DrawLayerText(SCREEN_LAYER_CURRENCY, 8, 32, "\\", attr);
        DrawLayerText(SCREEN_LAYER_CURRENCY, 40, 32, g_scratchBuffer, attr);
    }
}

b16 DrawInfoBar(i16 layout, i16 partial) {
    DrawIconLayerImage(g_clock.moonPhase);
    sprintf(g_scratchBuffer, "%2d", g_clock.moonPhase + 1);
    DrawLayerText(
        SCREEN_LAYER_MOON_PHASE,
        8,
        8,
        g_scratchBuffer,
        TEXT_ATTR_OPAQUE | TEXT_ATTR_FLAG1 | TEXT_ATTR_HALF_WIDTH
            | TEXT_ATTR(TEXT_COLOR_WHITE, TEXT_COLOR_BLACK, TEXT_COLOR_BLACK)
    );
    s_shownMoonPhase = g_clock.moonPhase;
    DrawMoneyCounters(layout);
    if (!partial || TestModeFlags(MODE_WORLD_MAP)) {
        DrawAreaInfo();
    }
    return false;
}

void DrawAreaInfo(void) {
    i16 floor;
    i16 x;
    ClearLocationCaption();
    if (!TestModeFlags(MODE_WORLD_MAP)) {
        strcpy(g_scratchBuffer, GetAreaName());
    } else {
        FormatWorldMapLocation();
    }
    DrawLayerText(
        SCREEN_LAYER_LOCATION,
        8,
        8,
        g_scratchBuffer,
        TEXT_ATTR_OPAQUE | TEXT_ATTR_FLAG1
            | TEXT_ATTR(TEXT_COLOR_WHITE, TEXT_COLOR_BLACK, TEXT_COLOR_BLACK)
    );
    floor = GetLevelFloor();
    DrawLayerText(
        SCREEN_LAYER_LOCATION,
        176,
        8,
        "    ",
        TEXT_ATTR_OPAQUE | TEXT_ATTR_FLAG1 | TEXT_ATTR_HALF_WIDTH
            | TEXT_ATTR(TEXT_COLOR_WHITE, TEXT_COLOR_BLACK, TEXT_COLOR_BLACK)
    );
    if (floor) {
        x = 176;
        if (floor < 0) {
            sprintf(g_scratchBuffer, "B%1dF", -floor);
            if (floor > -10) {
                x = 184;
            }
        } else {
            sprintf(g_scratchBuffer, " %2dF", floor);
        }
        DrawLayerText(
            SCREEN_LAYER_LOCATION,
            x,
            8,
            g_scratchBuffer,
            TEXT_ATTR_OPAQUE | TEXT_ATTR_FLAG1 | TEXT_ATTR_HALF_WIDTH
                | TEXT_ATTR(TEXT_COLOR_WHITE, TEXT_COLOR_BLACK, TEXT_COLOR_BLACK)
        );
    }
}

b16 RefreshInfoBar(i16 force) {
    if (force) {
        DrawInfoBar(s_nextLayout, true);
    } else if (s_shownMoonPhase != g_clock.moonPhase
               || s_shownMagnetite != RosterMemberAt(ROSTER_LEADER)->core.magnetite
               || s_shownMacca != RosterMemberAt(ROSTER_LEADER)->core.macca) {
        DrawInfoBar(s_nextLayout, true);
    }
    s_nextLayout = 1;
    return false;
}

b16 UpdateInfoBar(void) {
    if (g_fieldRedrawRequest) {
        DrawInfoBar(0, false);
        return false;
    }
    if (g_tickElapsed >= CLOCK_UPDATE_MOON) {
        DrawInfoBar(1, false);
    }
    return false;
}

static __inline void EnsureGridByteStorage(i32* grid) {
    if (!*grid) {
        *grid = AllocHandle(REGION_GRID_SIZE * REGION_GRID_SIZE);
    }
}

static __inline i16 GridByteIndex(i16 x, i16 y) {
    return y * REGION_GRID_SIZE + x;
}

void FillRegionRect(i16 x0, i16 y0, i16 x1, i16 y1, u8 value) {
    i16 x;
    i16 y;
    for (y = y0; y <= y1; y++) {
        for (x = x0; x <= x1; x++) {
            SetRoomRegion(x, y, value);
        }
    }
}

void SetRoomRegion(i16 x, i16 y, u8 value) {
    SetGridByte(&s_roomRegions, x, y, value);
}

void SetGridByte(i32* grid, i16 x, i16 y, u8 value) {
    u8* bytes;
    EnsureGridByteStorage(grid);
    bytes = HandleWritePtr(*grid);
    bytes[GridByteIndex(x, y)] = value;
}

void FillEmptyRegions(i16 width, i16 height, u8 value) {
    i16 x;
    i16 y;
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            if (GetRoomRegion(x, y) == REGION_NONE) {
                SetRoomRegion(x, y, value);
            }
        }
    }
}

u8 GetRoomRegion(i16 x, i16 y) {
    return GetGridByte(&s_roomRegions, x, y);
}

u8 GetGridByte(i32* grid, i16 x, i16 y) {
    u8* bytes;
    EnsureGridByteStorage(grid);
    bytes = HandleReadPtr(*grid);
    return bytes[GridByteIndex(x, y)];
}

b16 IsRegionFlagOn(u8* list, i16 offset) {
    b16 invert = list[offset + 2] != 0;
    return (IsCellFlagSet(list, offset) != false) ^ invert;
}

void MarkRegionList(u8* list, i16 stride, u8 code, i16 width, i16 height) {
    i16 offset = 0;
    for (;; code++) {
        u8* entry = &list[offset];
        if (list[offset] == 0xff && entry[1] == 0xff) {
            return;
        }
        if (list[offset] != 0xff) {
            if (!IsRegionFlagOn(list, offset + 4)) {
                FillRegionRect(entry[0], entry[1], entry[2], entry[3], code);
            }
            offset += stride;
        } else {
            if (!IsRegionFlagOn(list, offset + 1)) {
                FillEmptyRegions(width, height, code);
            }
            offset += stride - 3;
        }
    }
}

u8* FindRegionData(u8* list, i16 stride, i16 index) {
    i16 offset = 0;
    i16 i = 0;
    for (;;) {
        if (list[offset] == 0xff && list[offset + 1] == 0xff) {
            return NULL;
        }
        if (list[offset] != 0xff) {
            if (i == index) {
                return offset + list + 4;
            }
            offset += stride;
        } else {
            if (i == index) {
                return offset + list + 1;
            }
            offset += stride - 3;
        }
        i++;
    }
}

void MarkRoomRegions(u8* rooms, u8* doors, i16 width, i16 height) {
    FillRegionRect(0, 0, REGION_GRID_SIZE - 1, REGION_GRID_SIZE - 1, REGION_NONE);
    MarkRegionList(rooms, ROOM_ENTRY_SIZE, 0, width, height);
    MarkRegionList(doors, DOOR_ENTRY_SIZE, REGION_DOOR, width, height);
}

static __inline void SaveRoomRegions(i16 width, i16 height) {
    i16 x;
    i16 y;
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            SetPrevRegion(x, y, GetRoomRegion(x, y));
        }
    }
}

static __inline i16 RestoreRoomRegions(i16 width, i16 height) {
    i16 x;
    i16 y;
    i16 changed = 0;
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            changed |= GetRoomRegion(x, y) - GetPrevRegion(x, y);
            SetRoomRegion(x, y, GetPrevRegion(x, y));
        }
    }
    return changed;
}

i16 RoomRegionsChanged(u8* rooms, u8* doors, i16 width, i16 height) {
    SaveRoomRegions(width, height);
    MarkRoomRegions(rooms, doors, width, height);
    return RestoreRoomRegions(width, height);
}

void SetPrevRegion(i16 x, i16 y, u8 value) {
    SetGridByte(&s_prevRegions, x, y, value);
}

u8 GetPrevRegion(i16 x, i16 y) {
    return GetGridByte(&s_prevRegions, x, y);
}

i16 GetMapCellCode(i16 x, i16 y) {
    i16 width;
    i16 height;
    GetMapSize(&width, &height);
    x = WrapMapCoord(x, width);
    return GetRoomRegion(x, WrapMapCoord(y, height));
}

i16 GetPartyCellCode(void) {
    return GetMapCellCode(g_party.field.pos.x, g_party.field.pos.y);
}

i16 IsObjectCell(i16 code) {
    return code & REGION_DOOR;
}

i16 GetCellSpawnRate(i16 code) {
    DoorRegionData* table = GetCellObjectTable(code);
    if (!table) {
        return 0;
    }
    return table->spawnInterval;
}

i16 CellCodeDiffers(i16 code, i16 x, i16 y) {
    return GetMapCellCode(x, y) - code;
}

void ResetFieldScene(void) {
    ReleaseNpcTextures();
    ResetFieldLayer(FIELD_LAYER_SECOND);
    ResetFieldLayer(FIELD_LAYER_FIRST);
    SetCurrentRoomCode(-1);
}

i16 LookupCellObject(DoorRegionData* table, i16 layer) {
    if (table && layer >= 0 && layer <= 1) {
        return table->objects[layer];
    }
    return 0x20;
}

u8* GetRoomData(i16 code) {
    return FindRegionData(
        GetLevelList(LEVEL_LIST_ROOMS),
        ROOM_ENTRY_SIZE,
        code & (REGION_DOOR - 1)
    );
}

DoorRegionData* GetCellObjectTable(i16 code) {
    void* data =
        FindRegionData(GetLevelList(LEVEL_LIST_DOORS), DOOR_ENTRY_SIZE, code & (REGION_DOOR - 1));
    return data;
}

void EnterRoom(i16 code) {
    DoorRegionData* table;
    i16 object;
    SetCurrentRoomCode(code);
    if (code == REGION_NONE || code == -1) {
        return;
    }
    if (!IsObjectCell(code)) {
        u8* data = GetRoomData(code);
        if (data) {
            LoadAreaNpcImages(data);
        }
        return;
    }
    table = GetCellObjectTable(code);
    if (!table) {
        return;
    }
    object = LookupCellObject(table, 0);
    if (object >= HUMAN_ID_LIMIT && object <= OBJECT_KIND_END - 1) {
        LoadEnemyGroupSlot(FIELD_LAYER_FIRST, object);
    }
    object = LookupCellObject(table, 1);
    if (object >= HUMAN_ID_LIMIT && object <= OBJECT_KIND_END - 1) {
        LoadEnemyGroupSlot(FIELD_LAYER_SECOND, object);
    }
}

void UpdateCurrentRoom(void) {
    i16 code;
    if (!CellCodeDiffers(GetCurrentRoomCode(), g_party.field.pos.x, g_party.field.pos.y)) {
        if (g_party.field.pos.area == MAP_AREA_SHINJUKU_TOCHO_ALTERNATE
            && g_party.field.pos.level == 3 && g_party.field.pos.x == 3) {
            if (g_party.field.pos.y == 4) {
                LoadNpcTexture(0, 0x53, 0);
            } else if (g_party.field.pos.y == 5) {
                LoadNpcTexture(0, 0x4c, 0);
            }
        }
        return;
    }
    RequestFieldRefresh();
    ResetFieldObjects();
    ResetFieldScene();
    code = GetMapCellCode(g_party.field.pos.x, g_party.field.pos.y);
    EnterRoom(code);
    SpawnMapObjects(code);
}

void FinishDoorStep(void) {
    i16 x = g_party.field.pos.x;
    i16 y = g_party.field.pos.y;
    i16 direction = TurnDirection(g_party.field.pos.direction, g_party.field.moveCommand);
    StepMapCoordBy(&x, &y, direction, 0, -1);
    if (CellCodeDiffers(GetCurrentRoomCode(), x, y)) {
        i16 code;
        ResetFieldObjects();
        ResetFieldScene();
        code = GetMapCellCode(x, y);
        EnterRoom(code);
        SpawnMapObjects(code);
    }
}

i16 FindCellObject(i16 id, i16 x, i16 y) {
    i16 code = GetMapCellCode(x, y);
    DoorRegionData* table;
    if (!IsObjectCell(code)) {
        return CELL_OBJECT_INDEX_NONE;
    }
    table = GetCellObjectTable(code);
    if (!table) {
        return CELL_OBJECT_INDEX_NONE;
    }
    if (LookupCellObject(table, 0) == id) {
        return 0;
    }
    return LookupCellObject(table, 1) != id ? CELL_OBJECT_INDEX_NONE : 1;
}

i16 NextNpcSlot(void) {
    if (s_npcCount >= AREA_NPC_COUNT) {
        return AREA_NPC_SLOT_NONE;
    }
    return s_npcCount;
}

void CountPlacedNpc(void) {
    if (s_npcCount < AREA_NPC_COUNT) {
        s_npcCount++;
    }
}

i16 GetNpcImageOfCode(i16 code) {
    return s_npcDirectionMasks[code - CELL_AREA_NPC_MASK_ALL];
}

void ClearAreaNpcs(void) {
    s_npcCount = 0;
}

void AddAreaNpc(const u8* record) {
    i16 slot = NextNpcSlot();
    if (slot < 0) {
        return;
    }
    s_npcs[slot].x = *record++;
    s_npcs[slot].y = *record++;
    s_npcs[slot].directionMask = GetNpcImageOfCode(*record++);
    s_npcs[slot].flagBank = *record++;
    s_npcs[slot].flagIndex = *record++;
    s_npcs[slot].script = *record++;
    s_npcs[slot].entry = *record;
    s_npcs[slot].textureSlot = record[1];
    CountPlacedNpc();
}

b16 IsReservedObjectCell(const CellHead* cell) {
    if (cell->code >= CELL_AREA_NPC_MASK_ALL && cell->code <= CELL_AREA_NPC_MASK_EAST_WEST) {
        return true;
    }
    return false;
}

void DrawAreaNpcs(void) {
    i16 i;
    MapCoord offset;
    for (i = 0; i < s_npcCount; i++) {
        if (IsEventFlagSet(s_npcs[i].flagBank, s_npcs[i].flagIndex)) {
            continue;
        }
        if (s_npcs[i].x != g_viewCellX || s_npcs[i].y != g_viewCellY) {
            continue;
        }
        offset = GetApproachOffset(g_viewLateral, g_viewDepth);
        DrawNpcAt(offset.x, offset.y, g_viewDepth, &s_npcs[i], i);
    }
}

i16 GetAreaNpcCount(void) {
    return s_npcCount;
}

b32 IsAreaNpcGone(i16 npc) {
    return IsEventFlagSet(s_npcs[npc].flagBank, s_npcs[npc].flagIndex);
}

i16* GetAreaNpcCell(i16 npc) {
    return &s_npcs[npc].x;
}

i16 GetAreaNpcTextureSlot(i16 npc) {
    return s_npcs[npc].textureSlot;
}

AreaNpc* GetAreaNpc(i16 npc) {
    return &s_npcs[npc];
}

void MarkAreaNpcs(void) {
    i16 i;
    for (i = 0; i < s_npcCount; i++) {
        if (!IsEventFlagSet(s_npcs[i].flagBank, s_npcs[i].flagIndex)) {
            MarkMapCell(MAP_MARK_NPC, s_npcs[i].x, s_npcs[i].y);
        }
    }
}

void NotifyEncounterStart(void) {}

void NotifyEncounterEnd(void) {}

void ReleaseNpcTextures(void) {
    ReleaseObjectTextures();
}

void LoadNpcTexture(i16 slot, i16 code, i16 mode) {
    ImageRequest request;
    void* image;
    if (code == 0x2b && mode == 0 && g_party.field.pos.area == MAP_AREA_HATSUDAI
        && g_party.field.pos.level == 8) {
        if ((g_party.field.pos.x == 0xb && g_party.field.pos.y == 7)
            || (g_party.field.pos.x == 0xc && g_party.field.pos.y == 6)) {
            code = 0x24;
        }
    } else if (code == 0x53 && mode == 0
               && g_party.field.pos.area == MAP_AREA_SHINJUKU_TOCHO_ALTERNATE
               && g_party.field.pos.level == 3 && g_party.field.pos.y > 4) {
        code = 0x4c;
    }
    request.file = code + 0x4000;
    request.variant = 0;
    request.flags = ((u32)(mode & 0x80) >> 7) + 3;
    image = LoadImageBitmap(&request, mode);
    LoadObjectTexture(image, slot);
    FreeImageFile(image);
}

u32 Grb12ToRgb12(u16 grb);

u16* LoadNpcPalette(u16* colors) {
    i16 i;
    for (i = 0; i < NPC_PALETTE_COUNT; i++) {
        SetPaletteColor(i + NPC_PALETTE_FIRST, Grb12ToRgb12(*colors));
        colors++;
    }
    return colors;
}

void LoadAreaNpcImages(u8* record) {
    u8* p;
    i16 i;
    if (!record) {
        return;
    }
    p = (u8*)LoadNpcPalette((u16*)(record + 3));
    for (i = 0; i < NPC_TEXTURE_SLOTS; i++) {
        if (p[1] != 0xff) {
            LoadNpcTexture(i, p[0], p[1]);
        }
        p += 2;
    }
}

u32 GetNpcTexture(i16 slot) {
    if (slot >= 0 && slot < NPC_TEXTURE_SLOTS) {
        return g_npcTextures[slot].texture;
    }
    return 0;
}

u32 DrawNpcAt(i16 x, i16 y, i16 depth, AreaNpc* npc, i16 index) {
    if (depth == 0 || depth == -1) {
        return GetNpcTexture(npc->textureSlot);
    }
}

i16 RunFieldEffect(i16 effect) {
    switch (effect) {
        case FIELD_EFFECT_CODE_NONE:
            break;
        case FIELD_EFFECT_CODE_KNOCK_BACK_TARGET:
            return KnockBack(g_targetId);
        case FIELD_EFFECT_CODE_ILLUSION:
            return ShieldTarget();
        case FIELD_EFFECT_CODE_INVISIBLE:
            return SetTargetFlag21();
        case FIELD_EFFECT_CODE_ESTOMA:
            return ScatterObjects();
        case FIELD_EFFECT_CODE_TRAESTO:
            return RequestReturnToLeaderPoint();
        case FIELD_EFFECT_CODE_TRAPORT:
            return RequestReturnToLeaderMark();
        case FIELD_EFFECT_CODE_TRAFURI:
            return KnockBackActor();
        case FIELD_EFFECT_CODE_SABATOMA:
        case FIELD_EFFECT_CODE_SPAWN_SECOND_GROUP:
            return SpawnActorGroup();
        case FIELD_EFFECT_CODE_DESAMAN:
            return SealTarget();
        case FIELD_EFFECT_CODE_RAISE_ACCURACY_EVASION:
            return RaiseTargetFlag23();
        case FIELD_EFFECT_CODE_DOUBLE_MAX_HP_RAISE_WEAPON_STATS:
            return RaiseTargetFlag25();
        case FIELD_EFFECT_CODE_DOUBLE_MAX_POOLS_THEN_ASH:
            return RaiseTargetFlag26();
        case FIELD_EFFECT_CODE_SUCCEED_WITHOUT_ACTION:
            return FIELD_EFFECT_DONE;
    }
    return FIELD_EFFECT_NONE;
}

i16 KnockBack(i16 who) {
    i16* at;
    i16 direction;
    if (who < 0) {
        direction = g_party.field.pos.direction;
        at = &g_party.field.pos.x;
    } else {
        i16 object;
        i16 code;
        i16 x;
        i16 y;
        CharacterCore* actor;
        direction = OppositeDirection(g_party.field.pos.direction);
        object = GetLiveObject(who);
        if (object < 0) {
            return FIELD_EFFECT_FAILED;
        }
        actor = GetFieldActorCore(GetFieldActor(object));
        at = &GetFieldActor(object)->pos.x;
        if (TestCharacterFlag(actor, ACTOR_FLAG_ANCHORED)) {
            return FIELD_EFFECT_FAILED;
        }
        code = GetMapCellCode(at[0], at[1]);
        x = at[0];
        y = at[1];
        StepMapCoord(&x, &y, direction, MOVE_BACK);
        WrapMapPosition(&x, &y);
        if (CellCodeDiffers(code, x, y)) {
            return FIELD_EFFECT_FAILED;
        }
        if (IsCellBlocked(g_party.field.pos.level, CELL_SCAN_TEST, x, y)) {
            return FIELD_EFFECT_FAILED;
        }
    }
    if (WallStopsToward(at[0], at[1], direction, MOVE_BACK)) {
        return FIELD_EFFECT_FAILED;
    }
    StepMapCoord(&at[0], &at[1], direction, MOVE_BACK);
    RefreshFieldScene();
    return FIELD_EFFECT_DONE;
}

i16 ShieldTarget(void) {
    CharacterCore* target;
    if (g_targetId < 0) {
        target = GetCombatant(g_targetId);
        if (!target) {
            return FIELD_EFFECT_FAILED;
        }
        target->shield = target->pools.hp.max / 10;
        return FIELD_EFFECT_DONE;
    }
    return RespawnFieldObject(g_targetId, false, FIELD_OBJECT_NO_EVENT, true);
}

i16 SetTargetFlag21(void) {
    CharacterCore* target = GetCombatant(g_targetId);
    if (!target) {
        return FIELD_EFFECT_FAILED;
    }
    SetCharacterFlag(target, ACTOR_FLAG_INVISIBLE);
    return FIELD_EFFECT_DONE;
}

b16 ScatterObjects(void) {
    i16 i;
    u8* flags = GetCharacterFlags(GetRosterCharacter(ROSTER_LEADER));
    SetBit(flags, ACTOR_FLAG_ESTOMA);
    for (i = 0; i < FIELD_OBJECT_COUNT; i++) {
        i16 object = GetLiveObject(i);
        if (object >= 0 && !HasObjectInReach(REACH_SHARED_PARTY_CELL, -1, object)) {
            flags = GetCharacterFlags(GetCombatant(object));
            ClearBit(flags, ACTOR_FLAG_NOTICED);
        }
    }
    return true;
}

b16 RequestReturnToLeaderPoint(void) {
    CharacterCore* leader = GetRosterCharacter(ROSTER_LEADER);
    SetReturnPoint(
        leader->returnPosition.area,
        leader->returnPosition.level,
        leader->returnPosition.x,
        leader->returnPosition.y,
        leader->returnPosition.direction
    );
    return true;
}

b16 RequestReturnToLeaderMark(void) {
    CharacterCore* leader = GetRosterCharacter(ROSTER_LEADER);
    i16 area = leader->markPosition.area;
    i16 level = leader->markPosition.level;
    i16 x = leader->markPosition.x;
    i16 y = leader->markPosition.y;
    i16 direction = OppositeDirection(leader->markPosition.direction);
    OffsetMapCoordFacing(&x, &y, direction, 0, -1);
    SetReturnPoint(area, level, x, y, direction);
    return true;
}

i16 KnockBackActor(void) {
    i16 result;
    if (g_actorId >= 0) {
        return FIELD_EFFECT_FAILED;
    }
    result = KnockBack(g_actorId);
    if (result < 0) {
        return result;
    }
    if (HasObjectInReach(REACH_VERTICAL_OR_OCCUPIED, -1, 0)) {
        return FIELD_EFFECT_NONE;
    }
    ExchangeAbortPending(true);
    return FIELD_EFFECT_DONE;
}

i16 SpawnActorGroup(void) {
    i16 object = GetLiveObject(g_actorId);
    MapCoord* pos;
    if (object < 0) {
        return FIELD_EFFECT_FAILED;
    }
    pos = &GetFieldActor(object)->pos;
    SpawnSecondGroupActor(pos->x, pos->y, -1);
}

i16 SealTarget(void) {
    CharacterCore* actor = GetCombatant(g_actorId);
    CharacterCore* target;
    i16 race;
    if (g_targetId >= 0 && GetFieldMarker()) {
        SetActionResult(actor, BATTLE_ACTION_IMMUNE);
        return FIELD_EFFECT_NONE;
    }
    target = GetCombatant(g_targetId);
    if (!target) {
        return FIELD_EFFECT_FAILED;
    }
    if (IsHumanCharacter(target)) {
        return FIELD_EFFECT_NONE;
    }
    race = GetDemonRace(target->id);
    if (race == RACE_MAJIN || race == RACE_DEMONOID || race == RACE_JUUJIN
        || race == RACE_ISHTAR_BELIEVER || race == RACE_BAEL_BELIEVER || race == RACE_KYOUJIN
        || race == RACE_HEISHI || race == RACE_HITO || race == RACE_INU) {
        return FIELD_EFFECT_NONE;
    }
    SetActionResult(actor, BATTLE_ACTION_SUCCESS);
    SetCharacterFlag(target, ACTOR_FLAG_DESAMAN);
    return FIELD_EFFECT_DONE;
}

i16 RaiseTargetFlag23(void) {
    CharacterCore* target = GetCombatant(g_targetId);
    if (!target) {
        return FIELD_EFFECT_FAILED;
    }
    if (TestCharacterFlag(target, ACTOR_FLAG_MOON_ACCURACY_EVASION_UP) == true) {
        return FIELD_EFFECT_FAILED;
    }
    if (TestCharacterFlag(target, ACTOR_FLAG_MOON_ACCURACY_EVASION_DOWN) == true) {
        return FIELD_EFFECT_FAILED;
    }
    SetCharacterFlag(target, ACTOR_FLAG_MOON_ACCURACY_EVASION_UP);
    RecalcCharacterStats(target);
    return FIELD_EFFECT_DONE;
}

i16 RaiseTargetFlag25(void) {
    CharacterCore* target;
    if (!GetMoonPhase()) {
        return FIELD_EFFECT_FAILED;
    }
    target = GetCombatant(g_targetId);
    if (!target) {
        return FIELD_EFFECT_FAILED;
    }
    if (TestCharacterFlag(target, ACTOR_FLAG_MAX_HP_DOUBLE_WEAPON_BOOST) == true) {
        return FIELD_EFFECT_FAILED;
    }
    SetCharacterFlag(target, ACTOR_FLAG_MAX_HP_DOUBLE_WEAPON_BOOST);
    RecalcCharacterStats(target);
    return FIELD_EFFECT_DONE;
}

i16 RaiseTargetFlag26(void) {
    CharacterCore* target;
    if (!GetMoonPhase()) {
        return FIELD_EFFECT_FAILED;
    }
    target = GetCombatant(g_targetId);
    if (!target) {
        return FIELD_EFFECT_FAILED;
    }
    if (TestCharacterFlag(target, ACTOR_FLAG_MAX_POOLS_DOUBLE_ASH_PENDING) == true) {
        return FIELD_EFFECT_FAILED;
    }
    SetCharacterFlag(target, ACTOR_FLAG_MAX_POOLS_DOUBLE_ASH_PENDING);
    RecalcCharacterStats(target);
    return FIELD_EFFECT_DONE;
}

i16 ComputeRestoreAmount(i16 code, CharacterCore* user, u16 max) {
    double amount;
    if (code == RESTORE_AMOUNT_NONE) {
        return 0;
    }
    if (code == RESTORE_AMOUNT_FULL) {
        return max;
    }
    if (code == RESTORE_AMOUNT_HALF) {
        return max / 2;
    }
    if (code == RESTORE_AMOUNT_QUARTER) {
        return max / 4;
    }
    amount = GetStatTotal(user, STAT_MAGIC);
    if (amount < 0.0) {
        amount = 0.0;
    }
    amount = sqrt(amount);
    amount += code;
    amount *= RandomAverage(80, 120, 0);
    amount *= 0.01;
    return RoundToShort(amount);
}

static __inline void FillRestorePools(CurMax* hpPool, CurMax* mpPool, i16 hp, i16 mp) {
    g_hpChange = hp;
    FillPool(hpPool, hp, POOL_FILL_TO_MAX);
    FillPool(mpPool, mp, POOL_FILL_TO_MAX);
    g_mpChange = mp;
}

i16 ApplyRestoreEffect(i16 kind, i16 hp, CharacterCore* target, i16 mp) {
    i16 reportCondition;
    i16 revival;
    i16 sleep;
    CurMax* hpPool;
    CurMax* mpPool;
    u16 oldHp;
    u16 oldMp;
    ConditionSet* conditions;
    i16 wasZombie;
    sleep = CONDITION_CHANGE_NONE;
    reportCondition = true;
    revival = false;
    hpPool = GetCharacterHpPool(target);
    mpPool = GetCharacterMpPool(target);
    oldHp = hpPool->cur;
    oldMp = mpPool->cur;
    conditions = GetCharacterConditions(target);
    g_effectCondition = 0;
    wasZombie = HasCondition(conditions, CONDITION_ZOMBIE);
    switch (kind) {
        case RESTORE_EFFECT_POOLS:
            sleep = CONDITION_CHANGE_NONE;
            FillRestorePools(hpPool, mpPool, hp, mp);
            reportCondition = false;
            break;
        case CONDITION_DEAD:
        case CONDITION_DYING:
            revival = true;
        case CONDITION_COLLAPSE:
        case CONDITION_STONE:
        case CONDITION_PARALYSIS:
        case CONDITION_FREEZE:
        case CONDITION_POSSESSION:
        case CONDITION_ZOMBIE:
        case CONDITION_CURSE:
        case CONDITION_STUN:
        case CONDITION_SUFFOCATION:
        case CONDITION_BIND:
        case CONDITION_SLEEP:
        case CONDITION_PANIC:
        case CONDITION_POISON:
        case CONDITION_HALLUCINATION:
        case CONDITION_CHARM:
        case CONDITION_CONFUSION:
        case CONDITION_DANCE:
        case CONDITION_SHOCK:
        case CONDITION_ICE:
        case CONDITION_BURN:
        case CONDITION_BLIND:
        case CONDITION_MAGIC_SEAL:
        case CONDITION_DOZE:
        case CONDITION_BERSERK:
        case CONDITION_HIGH:
        case CONDITION_HAPPY:
        case CONDITION_TIPSY:
        case CONDITION_DRUNK:
        case CONDITION_SLIME:
        case CONDITION_SEVERE_POISON:
        case CONDITION_VAMPIRE:
        case CONDITION_INJURY:
            if (HasCondition(conditions, kind)) {
                g_effectCondition = kind;
            }
            ClearCondition(conditions, kind);
            FillRestorePools(hpPool, mpPool, hp, mp);
            break;
        case RESTORE_EFFECT_HP_PAST_MAX:
            g_hpChange = hp;
            FillPool(hpPool, hp, POOL_FILL_TO_USHORT_MAX);
            FillPool(mpPool, mp, POOL_FILL_TO_MAX);
            g_mpChange = mp;
            break;
        case RESTORE_EFFECT_MP:
            g_mpChange = hp;
            FillPool(mpPool, hp, POOL_FILL_TO_MAX);
            reportCondition = false;
            break;
        case RESTORE_EFFECT_HP_QUARTER_MP:
            g_hpChange = hp;
            FillPool(hpPool, hp, POOL_FILL_TO_MAX);
            g_mpChange = hp / 4;
            FillPool(mpPool, g_mpChange, POOL_FILL_TO_MAX);
            reportCondition = false;
            break;
        case RESTORE_EFFECT_MP_QUARTER_HP:
            g_mpChange = hp;
            FillPool(mpPool, hp, POOL_FILL_TO_MAX);
            g_hpChange = hp / 4;
            FillPool(hpPool, g_hpChange, POOL_FILL_TO_MAX);
            reportCondition = false;
            break;
        case RESTORE_EFFECT_MENTAL:
            ClearEffectConditions(conditions, s_mentalRecoveryConditions);
            sleep = EaseSleep(conditions);
            FillRestorePools(hpPool, mpPool, hp, mp);
            break;
        case RESTORE_EFFECT_EXTENDED_MENTAL:
            ClearEffectConditions(conditions, s_extendedMentalRecoveryConditions);
            sleep = EaseSleep(conditions);
            FillRestorePools(hpPool, mpPool, hp, mp);
            break;
        case RESTORE_EFFECT_POISON_PARALYSIS:
            ClearEffectConditions(conditions, s_poisonParalysisConditions);
            FillRestorePools(hpPool, mpPool, hp, mp);
            break;
        case RESTORE_EFFECT_EXTENDED_POISON_PARALYSIS:
            ClearEffectConditions(conditions, s_extendedPoisonParalysisConditions);
            FillRestorePools(hpPool, mpPool, hp, mp);
            break;
        case RESTORE_EFFECT_PHYSICAL:
            ClearEffectConditions(conditions, s_physicalRecoveryConditions);
            FillRestorePools(hpPool, mpPool, hp, mp);
            break;
        case RESTORE_EFFECT_FAINT:
            ClearEffectConditions(conditions, s_faintRecoveryConditions);
            FillRestorePools(hpPool, mpPool, hp, mp);
            revival = true;
            break;
        case RESTORE_EFFECT_DEATH:
            ClearEffectConditions(conditions, s_deathRecoveryConditions);
            FillRestorePools(hpPool, mpPool, hp, mp);
            revival = true;
            break;
        case RESTORE_EFFECT_DRAIN_MP:
            g_mpChange = -hp;
            DrainPool(mpPool, hp);
            FillPool(mpPool, mp, POOL_FILL_TO_MAX);
            g_mpChange = mp;
            reportCondition = false;
            break;
        case RESTORE_EFFECT_DRAIN_HP:
            g_hpChange = -hp;
            DrainPool(hpPool, hp);
            FillPool(mpPool, mp, POOL_FILL_TO_MAX);
            g_mpChange = mp;
            reportCondition = false;
            break;
        case RESTORE_EFFECT_GENERAL:
            ClearEffectConditions(conditions, s_generalRecoveryConditions);
            FillRestorePools(hpPool, mpPool, hp, mp);
            revival = true;
            break;
        case RESTORE_EFFECT_HEAL_IF_ALIGNMENT_B_ABOVE_NEUTRAL:
            if (GetAlignmentClassB(target) > ALIGNMENT_NEUTRAL) {
                g_hpChange = hp;
                FillPool(hpPool, target->pools.hp.max, POOL_FILL_TO_MAX);
            } else if (hpPool->cur > (target->pools.hp.max >> 3)) {
                hpPool->cur = target->pools.hp.max >> 3;
            }
            FillPool(mpPool, mp, POOL_FILL_TO_MAX);
            g_mpChange = mp;
            break;
        case RESTORE_EFFECT_SPECIAL:
            ClearEffectConditions(conditions, s_specialRecoveryConditions);
            sleep = EaseSleep(conditions);
            FillRestorePools(hpPool, mpPool, hp, mp);
            break;
        case RESTORE_EFFECT_HEAL_IF_ALIGNMENT_B_BELOW_NEUTRAL:
            if (GetAlignmentClassB(target) < ALIGNMENT_NEUTRAL) {
                g_hpChange = target->pools.hp.max - hpPool->cur;
                FillPool(hpPool, target->pools.hp.max, POOL_FILL_TO_MAX);
            }
            FillPool(mpPool, mp, POOL_FILL_TO_MAX);
            g_mpChange = mp;
            break;
    }
    if (!HasCondition(conditions, CONDITION_ZOMBIE) && wasZombie
        && !GetFatalCondition(conditions)) {
        RecalcEquippedStatTotals(&target->stats, GetCharacterEquipment(target));
        ApplyEquipmentEffects(target, EQUIP_EFFECT_STAT_UPDATE);
        RecalcDerivedStats(target);
        ResetBattleStatsToBase(target);
    }
    g_hpChange = hpPool->cur - oldHp;
    g_mpChange = mpPool->cur - oldMp;
    if (g_hpChange) {
        target->lastChange = g_hpChange;
    } else {
        target->lastChange = g_mpChange;
    }
    if (GetFatalCondition(conditions)) {
        hpPool->cur = 0;
        mpPool->cur = oldMp;
        g_mpChange = 0;
        g_hpChange = 0;
        target->lastChange = 0;
        return revival == true ? RESTORE_RESULT_NO_EFFECT_REPORTED
                               : RESTORE_RESULT_FATAL_WITHOUT_REVIVAL;
    }
    if (reportCondition) {
        if (!g_effectCondition) {
            if (sleep == CONDITION_CHANGE_SEVERE) {
                g_effectCondition = CONDITION_SLEEP;
            } else if (sleep == CONDITION_CHANGE_MILD) {
                g_effectCondition = CONDITION_DOZE;
            }
        }
        return g_effectCondition ? RESTORE_RESULT_EFFECT_REPORTED
                                 : RESTORE_RESULT_NO_EFFECT_REPORTED;
    }
    return target->lastChange ? RESTORE_RESULT_EFFECT_REPORTED : RESTORE_RESULT_NO_EFFECT_REPORTED;
}

i16 ConditionKindApplies(i16 kind, ConditionSet* conditions) {
    i16 result = 0;
    switch (kind) {
        case CONDITION_ASH:
        case CONDITION_DEAD:
        case CONDITION_DYING:
        case CONDITION_COLLAPSE:
        case CONDITION_STONE:
        case CONDITION_PARALYSIS:
        case CONDITION_FREEZE:
        case CONDITION_POSSESSION:
        case CONDITION_ZOMBIE:
        case CONDITION_CURSE:
        case CONDITION_STUN:
        case CONDITION_SUFFOCATION:
        case CONDITION_BIND:
        case CONDITION_SLEEP:
        case CONDITION_PANIC:
        case CONDITION_POISON:
        case CONDITION_HALLUCINATION:
        case CONDITION_CHARM:
        case CONDITION_CONFUSION:
        case CONDITION_DANCE:
        case CONDITION_SHOCK:
        case CONDITION_ICE:
        case CONDITION_BURN:
        case CONDITION_BLIND:
        case CONDITION_MAGIC_SEAL:
        case CONDITION_DOZE:
        case CONDITION_BERSERK:
        case CONDITION_HIGH:
        case CONDITION_HAPPY:
        case CONDITION_TIPSY:
        case CONDITION_DRUNK:
        case CONDITION_SLIME:
        case CONDITION_SEVERE_POISON:
        case CONDITION_VAMPIRE:
        case CONDITION_INJURY:
            result = HasCondition(conditions, kind);
            break;
        case RESTORE_EFFECT_MENTAL:
            result = LastConditionIn(conditions, s_mentalRecoveryConditions);
            break;
        case RESTORE_EFFECT_EXTENDED_MENTAL:
            result = LastConditionIn(conditions, s_extendedMentalRecoveryConditions);
            break;
        case RESTORE_EFFECT_POISON_PARALYSIS:
            result = LastConditionIn(conditions, s_poisonParalysisConditions);
            break;
        case RESTORE_EFFECT_EXTENDED_POISON_PARALYSIS:
            result = LastConditionIn(conditions, s_extendedPoisonParalysisConditions);
            break;
        case RESTORE_EFFECT_PHYSICAL:
            result = LastConditionIn(conditions, s_physicalRecoveryConditions);
            break;
        case RESTORE_EFFECT_FAINT:
            result = LastConditionIn(conditions, s_faintRecoveryConditions);
            break;
        case RESTORE_EFFECT_DEATH:
            result = LastConditionIn(conditions, s_deathRecoveryConditions);
            break;
        case RESTORE_EFFECT_GENERAL:
            result = LastConditionIn(conditions, s_generalRecoveryConditions);
            break;
        case RESTORE_EFFECT_SPECIAL:
            result = LastConditionIn(conditions, s_specialRecoveryConditions);
            break;
    }
    return result;
}
