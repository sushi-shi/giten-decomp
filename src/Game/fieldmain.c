#include <rva.h>

#include <File/DataFile.h>
#include <File/DataFileKind.h>
#include <File/DataTableId.h>
#include <Game/AbortFlag.h>
#include <Game/Analyze.h>
#include <Game/AreaMap.h>
#include <Game/AreaNpc.h>
#include <Game/Automap.h>
#include <Game/Clock.h>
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
#include <Game/LevelUp.h>
#include <Game/MapArea.h>
#include <Game/ModeFlags.h>
#include <Game/MoveCommand.h>
#include <Game/ObjectRecord.h>
#include <Game/Party.h>
#include <Game/PartyCommand.h>
#include <Game/PartyPick.h>
#include <Game/PartyStep.h>
#include <Game/Scene.h>
#include <Game/StateStack.h>
#include <Game/TreasureBox.h>
#include <Game/WaitState.h>
#include <Game/WorldMap.h>
#include <Gfx/Background.h>
#include <Gfx/ImageHandle.h>
#include <Gfx/Render.h>
#include <Gfx/Scene.h>
#include <Gfx/ScreenLayer.h>
#include <Gfx/ScreenMode.h>
#include <Input/Mouse.h>
#include <Mem/Handle.h>
#include <Platform/PlatformApi.h>
#include <Script/EventFlags.h>
#include <Script/ScenarioFlag.h>
#include <Script/ScriptVars.h>
#include <Sound/Sound.h>
#include <Ui/Hotspot.h>
#include <Ui/Message.h>
#include <Util/BitChangeMode.h>
#include <Util/BitSet.h>
#include <Util/Debug.h>
#include <Util/Range.h>
#include <Util/Scratch.h>

u8 g_leftFrontWalls[4][3];

u8 g_rightFrontWalls[4][3];

static u8 s_levelEvents[0x20] = {0};

static i16 s_returnDirection = VIEW_NORTH;

static i16 s_returnLevel = 0;

static i16 s_returnArea = MAP_AREA_HATSUDAI_SHELTER;

static i16 s_returnY = 0;

static i16 s_returnX = 0;

i16 g_pendingTalk = 0;

static b16 s_leaveToReturnPoint = false;

static i16 s_rebuildRoom = 0;

static b16 s_stayOnExit = false;

static i16 s_pendingSound = 0;

static i16 s_damageSteps = 0;

static i16 s_fieldSteps = 0;

static b16 s_eventRunning = false;

static i16 s_eventSound = 0;

static b16 s_keepEvents = false;

static i16 s_fieldImageMode = 0;

static i16 s_fieldActivity = 0;

static i16 s_autoMoveCapacity = 0;

static i16 s_autoMoveRead = 0;

static i16 s_autoMoveCount = 0;

static i16 s_savedX = 0;

static i16 s_savedY = 0;

static u32 s_fieldImageCacheA = 0;

static u32 s_fieldImageCacheB = 0;

static u32 s_fieldImageCacheC = 0;

static u32 s_fieldImage = 0;

static i32 s_eventTable = 0;

static i32 s_autoMoves = 0;

static i32 s_eventStates = 0;

#define GetObjectEventState(event) ((u8*)HandleWritePtr(s_eventStates) + (event))

static i16 s_enemyTick = 0;

u8 g_centerFrontWalls[5];

u8 g_rightSideWalls[5][3];

u8 g_leftSideWalls[5][3];

static i16 s_fieldImageCacheKey = -1;

static i16 s_fieldImageCacheVariant = -1;

static const i16 s_wallFrameOffsets[16] = {-1};

u8 g_leftViewOcclusion[48];

u8 g_rightViewOcclusion[48];

void SaveReturnPoint(void) {
    s_savedX = g_party.field.pos.x;
    s_savedY = g_party.field.pos.y;
}

i16 AdvancePartyMove(i16 command) {
    i16 wall;
    i16 step;
    i16 x;
    i16 y;
    for (;;) {
        switch (g_party.field.moveState) {
            case FIELD_MOVE_IDLE:
                if (command < MOVE_TURN_RIGHT) {
                    g_party.field.moveCommand = command;
                    g_party.field.moveState = FIELD_MOVE_STEPPING;
                } else {
                    command -= 3;
                    g_party.field.moveState = FIELD_MOVE_TURNING;
                    if (command == 3) {
                        g_party.field.turnsLeft = -1;
                    } else {
                        g_party.field.turnsLeft = command;
                    }
                }
                command = 0;
                continue;
            case FIELD_MOVE_STEPPING:
                SaveReturnPoint();
                g_party.field.moveState = FIELD_MOVE_IDLE;
                if (!IsStepBarred(
                        g_party.field.pos.x,
                        g_party.field.pos.y,
                        g_party.field.pos.direction,
                        g_party.field.moveCommand
                    )) {
                    wall = GetCellWall(
                        g_party.field.pos.direction,
                        g_party.field.moveCommand,
                        RevealAreaMapAt(g_party.field.pos.x, g_party.field.pos.y)
                    );
                    if (((wall == WALL_KIND_DOOR || wall == WALL_KIND_FLAG_BARRED_DOOR)
                         && g_party.field.moveCommand != MOVE_FORWARD)
                        || WallStops(wall, WALL_STOP_MOVEMENT) == WALL_STOP_SOLID) {
                        PlaySoundEffect(8);
                        return PARTY_MOVE_BLOCKED;
                    }
                    if (WallStops(wall, WALL_STOP_MOVEMENT)) {
                        PlayWallEffect();
                    }
                    AdvanceClock(RandomUpTo(4) + 3);
                    x = g_party.field.pos.x;
                    y = g_party.field.pos.y;
                    StepMapCoord(&x, &y, g_party.field.pos.direction, g_party.field.moveCommand);
                    g_party.field.pos.x = x;
                    g_party.field.pos.y = y;
                    MarkAutomapCell(g_party.field.pos.area, g_party.field.pos.level, x, y);
                    g_party.savedDirection = OppositeDirection(
                        TurnDirection(g_party.field.pos.direction, g_party.field.moveCommand)
                    );
                    PlaySoundEffect(0xc);
                    return PARTY_MOVE_DONE;
                }
                ShowMessage(
                    "\224\340\202\315\203\215\203b\203N\202\263\202\352\202\304\202\242\202\351",
                    0x3c
                );
                PlaySoundEffect(8);
                return PARTY_MOVE_BLOCKED;
            case FIELD_MOVE_TURNING:
                step = g_party.field.turnsLeft < 0 ? -1 : 1;
                g_party.field.pos.direction = TurnDirection(g_party.field.pos.direction, step);
                g_party.field.turnsLeft -= step;
                if (g_party.field.turnsLeft == 0) {
                    g_party.field.moveState = FIELD_MOVE_IDLE;
                    return PARTY_MOVE_DONE;
                }
                break;
        }
        return PARTY_MOVE_IN_PROGRESS;
    }
}

void SetSavedPoint(i16 x, i16 y, i16 direction) {
    s_savedX = x;
    s_savedY = y;
    g_party.savedDirection = direction;
}

void SetPartyDirection(i32 direction) {
    g_party.field.pos.direction = direction;
    TickStepDamage();
    TickFieldSteps();
}

void CommitPartyStep(void) {
    i16 x;
    i16 y;
    AdvanceClock(RandomUpTo(4) + 3);
    x = g_party.field.pos.x;
    y = g_party.field.pos.y;
    StepMapCoord(&x, &y, g_party.field.pos.direction, g_party.field.moveCommand);
    g_party.field.pos.x = x;
    g_party.field.pos.y = y;
    MarkAutomapCell(g_party.field.pos.area, g_party.field.pos.level, x, y);
    g_party.savedDirection =
        OppositeDirection(TurnDirection(g_party.field.pos.direction, g_party.field.moveCommand));
    PlaySoundEffect(0xc);
    TickStepDamage();
    TickFieldSteps();
}

void RestoreSavedPoint(void) {
    g_party.field.pos.x = s_savedX;
    g_party.field.pos.y = s_savedY;
    g_party.field.pos.direction = g_party.savedDirection;
    RebuildViewScene();
}

i16 StepParty(i16 direction) {
    i16 wall;
    if (FindObjectAtParty() >= 0) {
        return STEP_BLOCKED;
    }
    g_party.field.moveCommand = direction;
    SaveReturnPoint();
    g_party.field.moveState = FIELD_MOVE_IDLE;
    if (!IsStepBarred(
            g_party.field.pos.x,
            g_party.field.pos.y,
            g_party.field.pos.direction,
            g_party.field.moveCommand
        )) {
        wall = GetCellWall(
            g_party.field.pos.direction,
            g_party.field.moveCommand,
            RevealAreaMapAt(g_party.field.pos.x, g_party.field.pos.y)
        );
        if (((wall == WALL_KIND_DOOR || wall == WALL_KIND_FLAG_BARRED_DOOR)
             && g_party.field.moveCommand != MOVE_FORWARD)
            || WallStops(wall, WALL_STOP_MOVEMENT) == WALL_STOP_SOLID) {
            PlaySoundEffect(8);
            return STEP_BLOCKED;
        }
        return WallStops(wall, WALL_STOP_MOVEMENT) ? STEP_DOOR : STEP_WALK;
    }
    ShowMessage("\224\340\202\315\203\215\203b\203N\202\263\202\352\202\304\202\242\202\351", 0x3c);
    PlaySoundEffect(8);
    return STEP_BLOCKED;
}

void FreeAutoMoves(void) {
    s_autoMoves = FreeHandle(s_autoMoves);
    s_autoMoveCapacity = 0;
    s_autoMoveRead = 0;
    s_autoMoveCount = 0;
}

void ResetAutoMoves(void) {
    s_autoMoves = 0;
    FreeAutoMoves();
}

void GrowAutoMoves(i16 more) {
    if (!s_autoMoves) {
        s_autoMoveRead = 0;
        s_autoMoveCount = 0;
    }
    s_autoMoveCapacity += more;
    s_autoMoves = ResizeHandle(s_autoMoves, s_autoMoveCapacity);
}

void PushAutoMove(u8 move) {
    u8* moves;
    if (s_autoMoveCount >= s_autoMoveCapacity) {
        GrowAutoMoves(1);
    }
    moves = HandleWritePtr(s_autoMoves);
    moves[s_autoMoveCount++] = move;
}

b16 HasAutoMoves(void) {
    return s_autoMoveRead < s_autoMoveCount;
}

u8 PopAutoMove(void) {
    u8 move;
    u8* moves;
    if (!s_autoMoves) {
        return 0xff;
    }
    if (!HasAutoMoves()) {
        FreeAutoMoves();
        return 0xff;
    }
    moves = HandleReadPtr(s_autoMoves);
    move = moves[s_autoMoveRead++];
    if (!HasAutoMoves()) {
        FreeAutoMoves();
    }
    return move;
}

i16 SetPendingSound(i16 sound) {
    i16 old = s_pendingSound;
    s_pendingSound = sound;
    return old;
}

i16 ExchangeFieldActivity(i16 activity) {
    i16 old = s_fieldActivity;
    s_fieldActivity = activity;
    return old;
}

i16 GetFieldActivity(void) {
    return s_fieldActivity;
}

i16 RequestTalk(void) {
    g_pendingTalk = true;
    return g_pendingTalk;
}

void SetReturnPoint(i16 area, i16 level, i16 x, i16 y, i16 direction) {
    s_returnArea = area;
    s_returnLevel = level;
    s_returnX = x;
    s_returnY = y;
    s_returnDirection = direction;
    s_leaveToReturnPoint = true;
    ResetFieldObjects();
    SetSelectedHotspot(HOTSPOT_NONE);
}

void SetRoomRebuildRequest(i16 rebuild) {
    s_rebuildRoom = rebuild;
}

void MovePartyTo(i16 x, i16 y, i16 direction) {
    g_party.field.pos.x = x;
    g_party.field.pos.y = y;
    g_party.field.pos.direction = direction;
    SetRoomRebuildRequest(true);
    RebuildViewScene();
}

i16 GetReturnPoint(ReturnPoint* out) {
    out->area = s_returnArea;
    out->level = s_returnLevel;
    out->x = s_returnX;
    out->y = s_returnY;
    out->direction = s_returnDirection;
    return g_worldMapRequest;
}

void StoreReturnPointInLeader(void) {
    CharacterCore* leader = GetRosterCharacter(ROSTER_LEADER);
    SetSavedMapPosition(
        &leader->returnPosition,
        s_returnArea,
        s_returnLevel,
        s_returnX,
        s_returnY,
        s_returnDirection
    );
}

void SaveExitAdjacentPoint(void) {
    i16 x = g_party.field.pos.x;
    i16 y = g_party.field.pos.y;
    i16 direction = FindExitDirection(x, y);
    direction &= VIEW_DIRECTION_MASK;
    StepMapCoord(&x, &y, direction, MOVE_FORWARD);
    SetSavedPoint(x, y, direction);
}

i16 FindExitDirection(i16 x, i16 y) {
    i16 cell = RevealAreaMapAt(x, y);
    i16 side;
    for (side = 0; side < VIEW_DIRECTION_COUNT; side++) {
        if (GetCellWall(VIEW_NORTH, side, cell) == WALL_KIND_DOOR) {
            return side;
        }
    }
    for (side = 0; side < VIEW_DIRECTION_COUNT; side++) {
        if (GetCellWall(VIEW_NORTH, side, cell) == WALL_KIND_NONE) {
            return side;
        }
    }
    return VIEW_NONE;
}

i16 PickAnalyzeTarget(void) {
    i16 index;
    CharacterCore* target;
    if (!HasPendingNonNavigationRightClick()) {
        return FIELD_OBJECT_INDEX_NONE;
    }
    if (!CanOpenAutomap()) {
        return FIELD_OBJECT_INDEX_NONE;
    }
    index = GetSelectedHotspotObject();
    if (index == FIELD_OBJECT_INDEX_NONE) {
        return index;
    }
    ClearMouseClicks();
    target = GetFieldActorCore(GetFieldActor(index));
    if (!target) {
        return FIELD_OBJECT_INDEX_NONE;
    }
    ClearPendingNonNavigationRightClick();
    SetAnalyzeTarget(target);
    AddTrainingPoints(&GetCharacters()->core, BATTLE_GROUP_DEMON_INTERACTION, 1);
    return index;
}

i16 NextAutoMove(void) {
    i16 move = PopAutoMove();
    if (move == 0xff) {
        move = -1;
    }
    return move;
}

i16 GetFieldExplorationActive(void) {
    return g_fieldBattleActive;
}

void StartBoxScene(TreasureBox* box) {
    SceneScript script;
    SetGamePhase(FIELD_PHASE_EXPLORE);
    script = BeginBoxScene(box);
    PushFieldTextScene(script.script, script.entry);
    CloseFieldWindows();
    OpenTreasureBox(box);
    g_fieldBattleActive = false;
}

void StartNpcScene(AreaNpc* npc) {
    SceneScript script;
    SetGamePhase(FIELD_PHASE_EXPLORE);
    script = GetNpcScript(npc);
    PushFieldTextScene(script.script, script.entry);
    CloseFieldWindows();
    g_fieldBattleActive = false;
}

i16 RunPendingTalk(void) {
    b16 abort = ExchangeAbortPending(false);
    i16 objects = CountFieldObjects();
    i16 picked;
    FieldActor* actor;
    ExchangeAbortPending(abort);
    if (!objects) {
        g_pendingTalk = objects;
        return -1;
    }
    picked = RunPickTargetWindow(0, 3, TARGET_PICK_FIELD_OBJECT, 0);
    if (!picked) {
        return picked;
    }
    if (picked < 0) {
        g_pendingTalk = false;
        return -1;
    }
    actor = GetFieldActor(g_selectedObjectId);
    objects = FindLayerOfKind(actor->core.id);
    CloseMessageWindow();
    StartActorScene(0xe0, 0, objects + 1, actor);
    g_pendingTalk = false;
    AddTrainingPoints(&GetCharacters()->core, BATTLE_GROUP_DEMON_INTERACTION, 3);
    return 1;
}

b16 TickStepDamage(void) {
    if (IsEventFlagSet(EVENT_FLAG_BANK_SCENARIO_2, SCENARIO_2_STEP_DAMAGE_SUPPRESSED)) {
        s_damageSteps = 0;
        return false;
    }
    if (++s_damageSteps >= 3) {
        s_damageSteps = 0;
        DamageParty(-1, true);
        return true;
    }
    return false;
}

i16 TickFieldSteps(void) {
    if (++s_fieldSteps < 3) {
        return 0;
    }
    s_fieldSteps = 0;
    return TickPartySteps();
}

b16 RunFieldExploration(void) {
    u16 initialPhase = GetGamePhase();
    if (initialPhase != FIELD_PHASE_LOAD_AREA) {
        if (GetRenderMode() == RENDER_MODE_PANEL
            && g_worldMapRequest == WORLD_MAP_REQUEST_SAVED_SPOT) {
            SetPanelRenderMode();
        } else {
            SetViewRenderMode();
        }
    }
    switch (GetGamePhase()) {
        case FIELD_PHASE_LOAD_AREA:
            s_eventRunning = false;
            SetModeFlags(MODE_FIELD);
            ShowScreenLayer(SCREEN_LAYER_NAVIGATION);
            if (g_worldMapRequest > WORLD_MAP_REQUEST_NONE) {
                if (GetRenderMode() == RENDER_MODE_PANEL) {
                    HideScreenLayer(SCREEN_LAYER_NAVIGATION);
                }
                SetGamePhase(FIELD_PHASE_FADE_TO_WORLD_MAP);
                return false;
            }
            SetViewRenderMode();
            if (g_worldMapRequest < WORLD_MAP_REQUEST_NONE) {
                SetGamePhase(FIELD_PHASE_RETURN_TO_RETURN_POINT);
                g_worldMapRequest = WORLD_MAP_REQUEST_NONE;
                return false;
            }
            NextGamePhase();
            g_worldMapRequest = WORLD_MAP_REQUEST_NONE;
            LoadAreaMap(g_party.field.pos.area, g_party.field.pos.level);
            SaveReturnPoint();
        case FIELD_PHASE_ENTER_CELL:
            s_eventRunning = false;
            g_rewardMagnetite = 0;
            if (s_leaveToReturnPoint) {
                SetGamePhase(FIELD_PHASE_RETURN_TO_RETURN_POINT);
                return FlushFieldScreen();
            }
            NextGamePhase();
            RequestFieldRefresh();
            MarkAutomapCell(
                g_party.field.pos.area,
                g_party.field.pos.level,
                g_party.field.pos.x,
                g_party.field.pos.y
            );
            if (!ModifyEventFlag(0xf, 0xff, BIT_CHANGE_SET)
                && CheckCellEvent(g_party.field.pos.x, g_party.field.pos.y, g_party.field.pos.level)
                       == CELL_EVENT_SCRIPT) {
                CloseMessageWindow();
                SaveFieldPosition();
                SetGamePhase(FIELD_PHASE_ENTER_CELL);
                SetSceneScriptFromCell(
                    SCENE_CELL_EVENT_SCRIPT_OFFSET,
                    SCENE_CELL_EVENT_ENTRY_OFFSET
                );
                PushGameState(GAME_STATE_CELL_SCENE);
                RevealAutomapRoom(g_party.field.pos.x, g_party.field.pos.y);
                CancelFieldMap();
                ExchangeObjectsHidden(true);
                SaveExitAdjacentPoint();
                return FlushFieldScreen();
            }
            if (s_rebuildRoom) {
                s_rebuildRoom = 0;
                if (BuildRoomMap(1)) {
                    RespawnAreaActors();
                } else {
                    SpawnLevelObjects();
                    UpdateCurrentRoom();
                }
                RequestFieldRefresh();
            }
            if (s_pendingSound) {
                PlaySoundEffect(s_pendingSound);
                s_pendingSound = 0;
            }
            PushWaitAndStartScreenFade(SCREEN_FADE_FROM_BLACK, 1);
            if (g_party.field.pos.area == MAP_AREA_CHIYODA_LINE && g_party.field.pos.level == 3
                && g_party.field.pos.x == 5 && g_party.field.pos.y == 0) {
                SaveFieldPosition();
                return FlushFieldScreen();
            }
            break;
        case FIELD_PHASE_EXPLORE:
            if (g_worldMapRequest != WORLD_MAP_REQUEST_NONE) {
                SetGamePhase(FIELD_PHASE_LOAD_AREA);
                s_eventRunning = false;
                return false;
            }
            if (HasTurnElapsed() && TickPartyConditions()) {
                RequestFieldRefresh();
            }
            if (GrantBattleRewards()) {
                SetGamePhase(FIELD_PHASE_ENTER_CELL);
                PushGameState(GAME_STATE_LEVEL_UP);
                QueueScreenFadeAndWait(SCREEN_FADE_TO_BLACK, 1);
                PushWaitState(WAIT_INPUT_OR_FRAMES, WAIT_ON_ANY_INPUT, 0x50, -1);
                ShowPendingLevelUpMessage(g_scratchBuffer);
                s_eventRunning = false;
                return false;
            }
            s_fieldActivity = 0;
            if (ProcessPartyCasualties()) {
                RequestFieldRefresh();
            }
            if (CountFallenHumans()
                && !IsEventFlagSet(EVENT_FLAG_BANK_SCENARIO_2, SCENARIO_2_FALLEN_RESCUE_SUPPRESSED)
                && !g_fieldBattleActive) {
                CloseMessageWindow();
                PushFieldTextScene(0x1a, 6);
                s_eventRunning = false;
                return false;
            }
            if (FindAbleHumanMember() == -1) {
                if (g_party.field.pos.area == MAP_AREA_VIRTUAL_DUNGEON) {
                    CloseMessageWindow();
                    PushFieldTextScene(0x59, 6);
                    ClearRosterConditions();
                    s_eventRunning = false;
                    return false;
                }
                if (g_party.field.pos.area == MAP_AREA_HATSUDAI
                    && (g_party.field.pos.level == 0xc || g_party.field.pos.level == 0xd
                        || g_party.field.pos.level == 0xe)) {
                    CloseMessageWindow();
                    PushFieldTextScene(0x16, 0xd);
                    ClearRosterConditions();
                    s_eventRunning = false;
                    return false;
                }
                CloseMessageWindow();
                PushFieldTextScene(0x2a, 0);
                s_eventRunning = false;
                return false;
            }
            if (s_leaveToReturnPoint) {
                SetGamePhase(FIELD_PHASE_FADE_TO_RETURN_POINT);
                s_eventRunning = false;
                return FlushFieldScreen();
            }
            if (s_rebuildRoom) {
                s_rebuildRoom = 0;
                if (BuildRoomMap(1)) {
                    RespawnAreaActors();
                    RequestFieldRefresh();
                    s_eventRunning = false;
                    return false;
                }
                UpdateCurrentRoom();
                RequestFieldRefresh();
            }
            if (g_pendingTalk) {
                RunPendingTalk();
                s_eventRunning = false;
                return FlushFieldScreen();
            }
            if (g_fieldBattleActive) {
                i16 count = CountFieldObjects();
                if (count <= 0) {
                    if (count < 0) {
                        s_eventRunning = true;
                    }
                    PlaySoundEffect(SOUND_STOP);
                    ResetRosterBattleState();
                    CloseFieldWindows();
                    if (g_fieldBattleActive) {
                        MarkRewardsPending();
                        PlayLevelMusic();
                        AccessScriptReg(1, 0, 1 - s_eventRunning);
                        RunMessageScene(0xdd, 0x59, -1);
                        RequestFieldRefresh();
                    }
                    ResetRosterStatModifiers();
                    g_fieldBattleActive = false;
                    s_eventRunning = false;
                    return FlushFieldScreen();
                }
                s_eventRunning = false;
                if (RunPartyTurn(g_tickElapsed) > 0) {
                    break;
                }
            }
            s_eventRunning = false;
            s_fieldActivity = AdvanceObjectVanishFrames();
            if (g_tickElapsed != 0) {
                if ((s_enemyTick = (s_enemyTick + 1) & 3) == 0) {
                    RunFieldIdle();
                }
            }
            if (GetGameState() == GAME_STATE_FIELD_EXPLORATION && s_fieldActivity == 0) {
                PollFieldCommand();
            }
            TickEnemySpawnTimer();
            return FlushFieldScreen();
        case FIELD_PHASE_CELL_EVENT:
            ClearFieldPanelSelection();
            PrevGamePhaseKeepStep();
            if (GetGameStep() == 0) {
                DebugTrace("\n\202\253\202\275\202\327"); // きたべ
                RunCellEvent();
                UpdateCurrentRoom();
            }
            s_eventRunning = true;
            return FlushFieldScreen();
        case FIELD_PHASE_ANALYZE:
            s_eventRunning = false;
            if (!RunAnalyzeWindow()) {
                break;
            }
        case FIELD_PHASE_RESUME:
        case FIELD_PHASE_RESUME_ALIAS:
            SetGamePhase(FIELD_PHASE_EXPLORE);
            return FlushFieldScreen();
        case FIELD_PHASE_END_EVENT:
            s_eventRunning = false;
            NextGamePhase();
            if (s_eventSound) {
                PlaySoundEffect(s_eventSound);
                s_eventSound = 0;
            }
            RequestFieldRefresh();
            return FlushFieldScreen();
        case FIELD_PHASE_FADE_TO_RETURN_POINT:
            s_eventRunning = false;
            NextGamePhase();
            StartScreenFadeAndPushWait(SCREEN_FADE_TO_BLACK, 1);
            g_party.savedDirection = -1;
            g_worldMapRequest = WORLD_MAP_REQUEST_NONE;
            return FlushFieldScreen();
        case FIELD_PHASE_RETURN_TO_RETURN_POINT:
            s_eventRunning = false;
            s_leaveToReturnPoint = false;
            SetGamePhase(FIELD_PHASE_ENTER_CELL);
            g_party.field.pos.x = s_returnX;
            g_party.field.pos.level = s_returnLevel;
            g_party.field.pos.area = s_returnArea;
            g_party.field.pos.y = s_returnY;
            LoadAreaMap(g_party.field.pos.area, g_party.field.pos.level);
            MarkAutomapCell(
                g_party.field.pos.area,
                g_party.field.pos.level,
                g_party.field.pos.x,
                g_party.field.pos.y
            );
            if (s_returnDirection == VIEW_NONE) {
                s_returnDirection = FindExitDirection(s_returnX, s_returnY);
                if (s_returnDirection >= 0) {
                    g_party.field.pos.direction = (u8)s_returnDirection;
                }
                if (s_stayOnExit == false) {
                    StepMapCoord(
                        &g_party.field.pos.x,
                        &g_party.field.pos.y,
                        g_party.field.pos.direction,
                        MOVE_FORWARD
                    );
                    RebuildViewScene();
                }
                s_stayOnExit = false;
                SaveReturnPoint();
            }
            g_party.field.pos.direction = (u8)s_returnDirection;
            g_party.savedDirection = OppositeDirection(g_party.field.pos.direction);
            RebuildViewScene();
            return FlushFieldScreen();
        case FIELD_PHASE_FADE_TO_WORLD_MAP:
            s_eventRunning = false;
            NextGamePhase();
            StartScreenFadeAndPushWait(SCREEN_FADE_TO_BLACK, 1);
            return FlushFieldScreen();
        case FIELD_PHASE_CLOSE:
            ClearLayerSurface(SCREEN_LAYER_AUTOMAP);
            s_eventRunning = false;
            CloseMessageWindow();
            ResetFieldObjects();
            ResetFieldScene();
            FreeEffectBackdrop();
            FreeEffectFrames();
            FreeFieldImageCache();
            UnloadAreaMap();
            SetGameState(GAME_STATE_WORLD_MAP);
            ClearModeFlags(MODE_FIELD);
            return false;
    }
    return FlushFieldScreen();
}

void PollFieldCommand(void) {
    i16 move = NextAutoMove();
    if (move != -1) {
        RunMoveCommand(move, 1);
        return;
    }
    if (!QueryPickMode()) {
        AllowImmediateInput();
    }
    if (PickAnalyzeTarget() >= 0) {
        SetGamePhase(FIELD_PHASE_ANALYZE);
        return;
    }
    if (!g_fieldBattleActive) {
        FireCountdownEvent();
    }
}

void CancelFieldMap(void) {
    if (g_fieldBattleActive) {
        PlaySoundEffect(SOUND_STOP);
        CloseFieldWindows();
        PlayLevelMusic();
    }
    g_fieldBattleActive = false;
    g_pendingTalk = false;
}

void RunCellEvent(void) {
    i16 kind;
    i16 command;
    i16 map;
    u16 step;

    if (IsOnCellMark(false) == CELL_MARK_MATCH && GetGameStep() == 0) {
        return;
    }
    SaveFieldPosition();
    PayStepUpkeep();
    kind = CheckCellEvent(g_party.field.pos.x, g_party.field.pos.y, g_party.field.pos.level);
    switch (kind) {
        case CELL_EVENT_SCRIPT:
            SetGamePhase(FIELD_PHASE_ENTER_CELL);
            SetSceneScriptFromCell(SCENE_CELL_EVENT_SCRIPT_OFFSET, SCENE_CELL_EVENT_ENTRY_OFFSET);
            PushGameState(GAME_STATE_CELL_SCENE);
            RevealAutomapRoom(g_party.field.pos.x, g_party.field.pos.y);
            CancelFieldMap();
            StartScreenFadeAndPushWait(SCREEN_FADE_TO_BLACK, 1);
            ExchangeObjectsHidden(true);
            break;
        case CELL_EVENT_WORLD_EXIT:
            SetGamePhase(FIELD_PHASE_FADE_TO_WORLD_MAP);
            CancelFieldMap();
            ExchangeObjectsHidden(true);
            break;
        case CELL_EVENT_STAIRS:
            s_stayOnExit = false;
            if (HasAutoMoves()) {
                SetGamePhase(FIELD_PHASE_END_EVENT);
                CancelFieldMap();
                SetReturnPoint(
                    g_cellDestArea,
                    g_cellDestLevel,
                    g_cellDestX,
                    g_cellDestY,
                    VIEW_NONE
                );
                s_eventSound = 4;
                break;
            }
            SetSceneScript(0x7f04, 7);
        case CELL_EVENT_FROZEN_SCENE:
            PushGameState(GAME_STATE_FROZEN_FIELD_SCENE);
            CancelFieldMap();
            break;
        case CELL_EVENT_MARKED_WARP:
            s_stayOnExit = true;
            SetGamePhase(FIELD_PHASE_END_EVENT);
            CancelFieldMap();
            SetReturnPoint(
                g_cellDestArea,
                g_cellDestLevel,
                g_cellDestX,
                g_cellDestY,
                s_stayOnExit == true ? g_party.field.pos.direction : VIEW_NONE
            );
            SetCellMark(
                g_cellDestArea,
                g_cellDestLevel,
                g_cellDestX,
                g_cellDestY,
                s_stayOnExit == true ? g_party.field.pos.direction : -1
            );
            break;
        case CELL_EVENT_TRAP:
            if (!IsEventFlagSet(EVENT_FLAG_BANK_ITEM_EFFECTS, ITEM_EFFECT_CORE_SHIELD)) {
                RunCellTrap(1, g_party.field.pos.x, g_party.field.pos.y);
            }
            break;
        case CELL_EVENT_CHUTE:
            RunCellTrap(1, g_party.field.pos.x, g_party.field.pos.y);
            s_stayOnExit = true;
        case CELL_EVENT_WARP:
            SetGamePhase(FIELD_PHASE_END_EVENT);
            CancelFieldMap();
            SetReturnPoint(
                g_cellDestArea,
                g_cellDestLevel,
                g_cellDestX,
                g_cellDestY,
                s_stayOnExit == true ? g_party.field.pos.direction : -1
            );
            if (g_cellCode == CELL_WARP_HIDING_OBJECTS) {
                ExchangeObjectsHidden(true);
            }
            break;
        case CELL_EVENT_FORCED_MOVE:
            SetGamePhaseKeepStep(FIELD_PHASE_CELL_EVENT);
            if (g_cellCode >= CELL_FORCED_MOVE_NORTH && g_cellCode <= CELL_FORCED_MOVE_WEST) {
                command = TurnDirection(
                    g_cellCode - g_party.field.pos.direction - CELL_FORCED_MOVE_NORTH,
                    0
                );
                SetGameStep(0);
            } else if (g_cellCode == CELL_FORCED_MOVE_BACK) {
                command = TurnDirection(
                    TurnDirection(g_party.savedDirection, 2) - g_party.field.pos.direction,
                    0
                );
                SetGameStep(0);
            } else if (g_cellCode == CELL_SPIN_LEFT) {
                command = MOVE_TURN_LEFT;
                SetGameStep(0);
            } else {
                if ((step = GetGameStep()) == 0) {
                    SetGameStep(g_cellCode - CELL_SPIN_RIGHT);
                } else {
                    SetGameStep(step - 1);
                }
                command = MOVE_TURN_RIGHT;
            }
            RunMoveCommand(command, 0);
            RequestFieldRefresh();
            break;
        case CELL_EVENT_OBJECT:
            PushGameState(GAME_STATE_FIELD_TEXT_SCENE);
            CancelFieldMap();
            break;
        case CELL_EVENT_BATTLE:
            SetGamePhase(FIELD_PHASE_EXPLORE);
            kind = g_cellDestY;
            map = (u8)kind << 8 | g_cellDestX;
            MarkFieldRefresh();
            EnterFieldMap(map, -1, 100, -1, 100, FIELD_MAP_CELL_EVENT);
            break;
        case CELL_EVENT_FADE_SCENE:
            SetGamePhase(FIELD_PHASE_ENTER_CELL);
            SetSceneScriptFromCell(SCENE_CELL_FADE_SCRIPT_OFFSET, SCENE_CELL_FADE_ENTRY_OFFSET);
            PushGameState(GAME_STATE_CELL_SCENE);
            CancelFieldMap();
            StartScreenFadeAndPushWait(SCREEN_FADE_TO_BLACK, 1);
            ExchangeObjectsHidden(true);
            MarkSceneDirty();
            break;
    }
}

void RequestReturnToCurrentCell(void) {
    SetReturnPoint(
        g_party.field.pos.area,
        g_party.field.pos.level,
        g_party.field.pos.x,
        g_party.field.pos.y,
        g_party.field.pos.direction
    );
    SetAreaFlagPreservation(true, true);
}

void ResetFieldMemory(void) {
    if (!s_eventStates) {
        s_eventStates = AllocHandle(0x100);
    }
    if (!s_keepEvents) {
        u32* states = HandleWritePtr(s_eventStates);
        i32 i;
        for (i = 0; i < 0x40; i++) {
            states[i] = 0;
        }
    }
}

void ResetLevelEvents(void) {
    if (!s_keepEvents) {
        memset(s_levelEvents, 0, sizeof(s_levelEvents));
    }
    ResetFieldMemory();
}

void MarkLevelEvent(i16 level) {
    SetBit(s_levelEvents, level);
}

b32 TestLevelEvent(i16 level) {
    s_keepEvents = false;
    return TestBit(s_levelEvents, level);
}

b16 RaiseObjectEvent(i16 event, i16 queued) {
    u8* state;
    if (!s_eventStates) {
        ResetFieldMemory();
    }
    if (event < 0 || event >= 0x100) {
        event = 0;
    }
    state = GetObjectEventState(event);
    if (*state == OBJECT_EVENT_DONE) {
        return false;
    }
    if (queued) {
        *state = OBJECT_EVENT_QUEUED;
    } else {
        *state = OBJECT_EVENT_RAISED;
    }
    return true;
}

void QueueObjectEvent(i16 event) {
    u8* state;
    if (!s_eventStates) {
        ResetFieldMemory();
    }
    if (event < 0 || event >= 0x100) {
        event = 0;
    }
    state = GetObjectEventState(event);
    if (*state == OBJECT_EVENT_QUEUED) {
        *state = OBJECT_EVENT_DONE;
    }
}

i16 HasQueuedObjectEvents(void) {
    i16 count;
    u8* state;
    i32 i;
    if (!s_eventStates) {
        ResetFieldMemory();
    }
    count = 0;
    state = HandleWritePtr(s_eventStates);
    for (i = 0x100; i != 0; i--) {
        if (*state == OBJECT_EVENT_QUEUED) {
            count++;
        }
        state++;
    }
    return count;
}

i16 SaveFieldMemory(FILE* fp) {
    u8* states;
    i32 stateErrors;
    i32 bitErrors;
    if (!s_eventStates) {
        ResetFieldMemory();
    }
    states = HandleWritePtr(s_eventStates);
    stateErrors = 0x100 - fwrite(states, 1, 0x100, fp);
    bitErrors = 0x20 - fwrite(s_levelEvents, 1, 0x20, fp);
    return bitErrors + stateErrors;
}

i16 LoadFieldMemory(FILE* fp) {
    u8* states;
    i16 stateErrors;
    i16 bitErrors;
    if (!s_eventStates) {
        ResetFieldMemory();
    }
    states = HandleWritePtr(s_eventStates);
    stateErrors = 0x100 - fread(states, 1, 0x100, fp);
    bitErrors = 0x20 - fread(s_levelEvents, 1, 0x20, fp);
    s_keepEvents = stateErrors + bitErrors == 0;
    return stateErrors + bitErrors;
}

void LoadFieldEventTable(void) {
    FILE* fp = OpenDataFile(DATA_TABLE_FIELD_EVENTS, DATA_FILE_TABLE, 0);
    s_eventTable = ReadRawHandle(fp);
    CloseDataFile(fp);
}

void MergeViewOcclusionMask(u8** table, i16 index, void* destination) {
    i32 count;
    i32 offset;
    void* sourceBytes;
    u16* source;
    u16* output;
    count = 8;
    memcpy(&offset, *table + index * sizeof(u16), sizeof(offset));
    sourceBytes = *table + offset - 2;
    source = sourceBytes;
    output = destination;
    do {
        u16 bits = *source++;
        *output++ |= bits;
    } while (--count);
}

void MarkFieldViewCells(i16 unused, i16 x, i16 y, i16 direction) {
    MarkVisibleFieldCells(0, x, y, direction);
}

void MarkVisibleFieldCells(i16 unused, i16 x, i16 y, i16 direction) {
    i16 cellY;
    i16 width;
    i16 height;
    i16 along;
    i16 across;
    i16 opposite;
    i16 index;
    i16 cellX;
    GetMapSize(&width, &height);
    BuildViewOcclusion(x, y, direction, 0);
    for (along = -3; along <= 0; along++) {
        for (across = -3; across <= 0; across++) {
            opposite = -across;
            index = opposite - along * 4;
            if (across != 0 && g_leftViewOcclusion[index] != 0xff) {
                cellX = x;
                cellY = y;
                OffsetMapCoord(&cellX, &cellY, direction, across, along);
                cellY = cellY * width + cellX;
                MarkDrawCell(cellY);
            }
            if (across != 0 && g_rightViewOcclusion[index] != 0xff) {
                cellX = x;
                cellY = y;
                OffsetMapCoord(&cellX, &cellY, direction, -across, along);
                cellY = cellY * width + cellX;
                MarkDrawCell(cellY);
            }
            if (across == 0
                && (g_leftViewOcclusion[index] != 0xff || g_rightViewOcclusion[index] != 0xff)) {
                cellX = x;
                cellY = y;
                OffsetMapCoord(&cellX, &cellY, direction, 0, along);
                cellY = cellY * width + cellX;
                MarkDrawCell(cellY);
            }
        }
    }
}

#define MergeViewOcclusionEntry(masks, index)                                                      \
    MergeViewOcclusionMask(HandleReadPtr(s_eventTable), (index), (masks) + (index))

void BuildViewOcclusion(i16 x, i16 y, const i16 direction, i16 unused) {
    i16 along;
    i16 across;
    i16 opposite;
    memset(g_leftViewOcclusion, 0, sizeof(g_leftViewOcclusion));
    memset(g_rightViewOcclusion, 0, sizeof(g_rightViewOcclusion));
    for (along = 0; along >= -3; along--) {
        opposite = 0;
        for (across = 0; across <= 3; opposite--, across++) {
            i16 index;
            index = (-along) * 4 + across;
            {
                const u16 rightWall = GetWallAtOffset(x, y, direction, across, along);
                if (GetCellWallStop(direction, 0, rightWall)) {
                    MergeViewOcclusionEntry(g_rightViewOcclusion, index + 16);
                }
                if (GetCellWallStop(direction, 1, rightWall)) {
                    MergeViewOcclusionEntry(g_rightViewOcclusion, index);
                }
            }
            {
                const u16 leftWall = GetWallAtOffset(x, y, direction, opposite, along);
                if (GetCellWallStop(direction, 0, leftWall)) {
                    MergeViewOcclusionEntry(g_leftViewOcclusion, index + 16);
                }
                if (GetCellWallStop(direction, 3, leftWall)) {
                    MergeViewOcclusionEntry(g_leftViewOcclusion, index);
                }
            }
        }
    }
}

void RedrawFieldAt(i16 x, i16 y, i16 direction) {
    SampleViewWalls(x, y, direction);
    UpdateViewCells(x, y);
}

void SampleViewWalls(i16 x, i16 y, i16 direction) {
    i16 along;
    i16 across;
    u16 wall;
    memset(g_centerFrontWalls, 0, sizeof(g_centerFrontWalls));
    memset(g_leftSideWalls, 0, sizeof(g_leftSideWalls));
    memset(g_rightSideWalls, 0, sizeof(g_rightSideWalls));
    memset(g_leftFrontWalls, 0, 4 * sizeof(g_leftFrontWalls[0]));
    memset(g_rightFrontWalls, 0, 4 * sizeof(g_rightFrontWalls[0]));
    for (along = 0; along >= -4; along--) {
        wall = GetWallAtOffsetClamped(x, y, direction, 0, along);
        wall = RotateByDirection(wall, direction);
        g_centerFrontWalls[-along] = WallStops(wall, WALL_STOP_GEOMETRY);
    }
    for (along = 0; along >= -4; along--) {
        for (across = 0; across > -3; across--) {
            wall = GetWallAtOffsetClamped(x, y, direction, across, along);
            wall = RotateByDirection(wall, direction + 3);
            g_leftSideWalls[-along][-across] = WallStops(wall, WALL_STOP_GEOMETRY);
        }
    }
    for (along = 0; along >= -3; along--) {
        for (across = -1; across >= -3; across--) {
            wall = GetWallAtOffsetClamped(x, y, direction, across, along);
            wall = RotateByDirection(wall, direction);
            g_leftFrontWalls[-along][-across - 1] = WallStops(wall, WALL_STOP_GEOMETRY);
        }
    }
    for (along = 0; along >= -4; along--) {
        for (across = 0; across < 3; across++) {
            wall = GetWallAtOffsetClamped(x, y, direction, across, along);
            wall = RotateByDirection(wall, direction + 1);
            g_rightSideWalls[-along][across] = WallStops(wall, WALL_STOP_GEOMETRY);
        }
    }
    for (along = 0; along >= -3; along--) {
        for (across = 1; across <= 3; across++) {
            wall = GetWallAtOffsetClamped(x, y, direction, across, along);
            wall = RotateByDirection(wall, direction);
            g_rightFrontWalls[-along][across - 1] = WallStops(wall, WALL_STOP_GEOMETRY);
        }
    }
}

i16 GetViewVisibility(i16 across, i16 along, i16 side) {
    i16 index;
    if (along > 0) {
        return 0;
    }
    if (along < 0) {
        along = -along;
    }
    index = along * 4;
    if (across < 0) {
        index -= across;
    } else {
        index += across;
    }
    if (across < 0) {
        if (side == 0) {
            return (g_leftViewOcclusion[index] & 0xf0) - 0xf0;
        }
        return (g_leftViewOcclusion[index] & 0x0f) - 0x0f;
    }
    if (across > 0) {
        if (side == 0) {
            return (g_rightViewOcclusion[index] & 0xf0) - 0xf0;
        }
        return (g_rightViewOcclusion[index] & 0x0f) - 0x0f;
    }
    if (side < 0) {
        return (g_leftViewOcclusion[index] & 0x0f) - 0x0f;
    }
    if (side > 0) {
        return (g_rightViewOcclusion[index] & 0x0f) - 0x0f;
    }
    return ((g_leftViewOcclusion[index] & 0xf0) - 0xf0)
           | ((g_rightViewOcclusion[index] & 0xf0) - 0xf0);
}

void FreeFieldImageCache(void) {
    s_fieldImageCacheKey = -1;
    s_fieldImageCacheVariant = -1;
    s_fieldImageCacheA = ResetCachedImageHandle(s_fieldImageCacheA);
    s_fieldImageCacheB = ResetCachedImageHandle(s_fieldImageCacheB);
    s_fieldImageCacheC = ResetCachedImageHandle(s_fieldImageCacheC);
}

void SelectFieldImageCache(i16 id, i16 variant) {
    id = (id | 0x100) << 4;
    if (s_fieldImageCacheKey != id || s_fieldImageCacheVariant != variant) {
        FreeFieldImageCache();
        s_fieldImageCacheKey = id;
        s_fieldImageCacheVariant = variant;
    }
}

void ReleaseFieldImage(void) {
    s_fieldImage = ResetCachedImageHandle(s_fieldImage);
}

void LoadFieldImage(i16 image, i16 variant, i16 mode) {
    ImageRequest request;
    if (image == SCENE_PICTURE_FILE_BASE) {
        image = 0x5049;
        variant = 0;
        mode = 0;
    }
    ReleaseFieldImage();
    s_fieldImageMode = mode;
    request.file = image;
    request.variant = variant;
    request.flags = 1;
    LoadRequestedScenePicture(request, variant);
}

void VisitVisibleCellWalls(i16 view, i16 across, i16 along, i16 direction, u16 cell) {
    i16 width;
    i16 depth;
    i16 index;
    i16 stop;
    if (cell == 0xffff) {
        return;
    }
    width = across;
    if (width < 0) {
        width = -width;
    }
    depth = along;
    if (depth < 0) {
        depth = -depth;
    }
    index = width + depth * 4;
    if (across <= 0 && (g_leftViewOcclusion[index] & 0x0f) != 0x0f) {
        stop = GetCellWallStop(direction, 3, cell);
        stop = WallStops(stop, WALL_STOP_GEOMETRY);
        if (stop == true) {
            AreObjectsHidden(view, across, along, -1);
        } else {
            GetCellWallStop(direction, 3, cell);
        }
    }
    if (across >= 0 && (g_rightViewOcclusion[index] & 0x0f) != 0x0f) {
        stop = GetCellWallStop(direction, 1, cell);
        stop = WallStops(stop, WALL_STOP_GEOMETRY);
        if (stop == true) {
            AreObjectsHidden(view, across, along, 1);
        } else {
            GetCellWallStop(direction, 1, cell);
        }
    }
    if (across < 0 && (g_leftViewOcclusion[index] & 0xf0) != 0xf0) {
        stop = GetCellWallStop(direction, 0, cell);
        stop = WallStops(stop, WALL_STOP_GEOMETRY);
        if (stop == true) {
            AreObjectsHidden(view, across, along, 0);
        } else {
            GetCellWallStop(direction, 0, cell);
        }
    }
    if (across > 0 && (g_rightViewOcclusion[index] & 0xf0) != 0xf0) {
        stop = GetCellWallStop(direction, 0, cell);
        stop = WallStops(stop, WALL_STOP_GEOMETRY);
        if (stop == true) {
            AreObjectsHidden(view, across, along, 0);
        } else {
            GetCellWallStop(direction, 0, cell);
        }
    }
    if (across == 0) {
        stop = GetCellWallStop(direction, 0, cell);
        stop = WallStops(stop, WALL_STOP_GEOMETRY);
        if (stop == true) {
            AreObjectsHidden(view, 0, along, 0);
        } else {
            GetCellWallStop(direction, 0, cell);
        }
        if (along == 0) {
            GetWarpCodeAtOffset(0, 0);
        }
    }
}
