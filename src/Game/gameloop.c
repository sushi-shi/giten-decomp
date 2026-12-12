#include <rva.h>

#include <Game/AreaMap.h>
#include <Game/Attack.h>
#include <Game/AutomapData.h>
#include <Game/BagItems.h>
#include <Game/Clock.h>
#include <Game/DemonTable.h>
#include <Game/DropTable.h>
#include <Game/Familiarity.h>
#include <Game/FieldMain.h>
#include <Game/FieldObject.h>
#include <Game/FieldScreen.h>
#include <Game/FieldSupport.h>
#include <Game/GameLoop.h>
#include <Game/Growth.h>
#include <Game/ItemRecord.h>
#include <Game/Party.h>
#include <Game/PlayTime.h>
#include <Game/Skill.h>
#include <Game/StateStack.h>
#include <Game/WorldMap.h>
#include <Gfx/Motion.h>
#include <Gfx/Shot.h>
#include <Gfx/Vram.h>
#include <Input/Mouse.h>
#include <Script/EventFlags.h>
#include <Script/ScriptVars.h>
#include <Sound/Sound.h>
#include <Text/Font.h>
#include <Text/TextWindow.h>
#include <Ui/Message.h>

#include <string.h>

i32 g_scriptVars[SCRIPT_VAR_COUNT];

i16 g_cellX = 0;

i16 g_cellY = 0;

u8 g_cellCode = CELL_NONE;

u8 g_cellDestDirection = 0;

i16 g_cellDestX = 0;

i16 g_cellDestY = 0;

i16 g_cellDestLevel = 0;

i16 g_cellDestArea = 0;

i16 g_featureMask;

static i16 s_legacyListCount = 0;

i16 g_quitRequest = 0;

static i16 s_longFrame = 0;

static i16 s_quitArea = -1;
static i16 s_quitLevel = -1;
static i16 s_quitX = -1;
static i16 s_quitY = -1;
static i16 s_quitDirection = -1;

i16 g_infoPlane;

b16 InitGameData(void) {
    ClearScriptVars();
    ResetSceneInput();
    PlayMusic(5, true);
    ResetSubscreen();
    InitTextPlaneSlots();
    g_infoPlane = CreateTextPlane(0, 0x4001);
    LoadMask();
    LoadEffectTables();
    PreloadScriptFiles();
    LoadSkillTables();
    LoadItemFiles();
    LoadEquipTable();
    ClearBag();
    LoadGunDistributionTable();
    LoadMoonTable();
    LoadDemonTables();
    LoadLearnableSkillTables();
    g_featureMask = 0xc000;
    InitFieldObjects();
    ClearAnalyzed();
    LoadFieldMessages();
    LoadEncounterWeights();
    LoadFieldEventTable();
    InitClock();
    ResetEventFlags();
    ClearDropSlots();
    return false;
}

void ClearScriptVars(void) {
    memset(g_scriptVars, 0, sizeof(g_scriptVars));
}

void ResetGameSession(void) {
    ClearGameStateStack();
    ResetFieldCursors();
    InitFieldPanels();
    InitAutomap();
    InitNewGame();
}

i16 SetLongFrame(i16 longFrame) {
    i16 old = s_longFrame;
    s_longFrame = longFrame;
    return old;
}

b16 TickGameTasks(void) {
    TickMessageWindow();
    RunMessageHook();
    TickCounter();
    return false;
}

b16 StartGame(void) {
    InitGameData();
    ResetGameSession();
    g_mouseLeftClick = MOUSE_CLICK_NONE;
    g_mouseRightClick = MOUSE_CLICK_NONE;
    SetGameState(GAME_STATE_PICTURE_TRANSITION);
    return false;
}

i16 StepGame(void) {
    i16 state;
    LatchMouseClicks();
    g_tickElapsed = TickGameClock(0);
    state = DispatchGameState();
    if (state == -1) {
        g_quitRequest = -1;
    }
    TickGameTasks();
    state |= s_longFrame;
    s_longFrame = 0;
    g_mouseLeftClick = MOUSE_CLICK_NONE;
    g_mouseRightClick = MOUSE_CLICK_NONE;
    AdvancePlayTime(state ? 31 : 24);
    if (g_party.field.pos.area == s_quitArea && g_party.field.pos.level == s_quitLevel
        && g_party.field.pos.x == s_quitX && g_party.field.pos.y == s_quitY
        && g_party.field.pos.direction == s_quitDirection) {
        g_quitRequest = -1;
    }
    return g_quitRequest;
}
