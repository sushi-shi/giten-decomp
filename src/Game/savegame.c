#include <rva.h>

#include <Game/AreaMap.h>
#include <Game/BagItems.h>
#include <Game/Character.h>
#include <Game/CharInfo.h>
#include <Game/Clock.h>
#include <Game/DebugMenu.h>
#include <Game/Familiarity.h>
#include <Game/FieldMain.h>
#include <Game/FieldMap.h>
#include <Game/FieldObject.h>
#include <Game/FieldView.h>
#include <Game/GameLoop.h>
#include <Game/GameState.h>
#include <Game/GemItems.h>
#include <Game/ModeFlags.h>
#include <Game/ObjectRecord.h>
#include <Game/Party.h>
#include <Game/PlayTime.h>
#include <Game/SaveGame.h>
#include <Game/StateStack.h>
#include <Gfx/ScreenSave.h>
#include <Input/Mouse.h>
#include <Platform/PlatformApi.h>
#include <Script/EventFlags.h>
#include <Text/Font.h>
#include <Text/TextAttr.h>
#include <Text/TextPlane.h>
#include <Text/TextWindow.h>
#include <Ui/MenuBox.h>
#include <Ui/MenuStep.h>
#include <Util/Scratch.h>

#include <stdio.h>
#include <string.h>

static i32 s_systemEntryCount = 3;
static SystemMenuEntry s_systemEntries[4] = {
    {false, "\203\111\201\133\203\147\203\175\203\142\203\163\203\223\203\117"},
    {false, "\203\111\201\133\203\147\203\151\203\162\203\121\201\133\203\126\203\207\203\223"},
    {false, "\203\121\201\133\203\200\222\206\222\146"},
    {false, NULL},
};

static SystemMenuEntry s_quitEntries[2] = {
    {false, "\222\206\222\146\202\267\202\351"},         // "中断する" (quit)
    {false, "\222\206\222\146\202\265\202\310\202\242"}, // "中断しない" (don't quit)
};

static SystemMenuEntry s_displayEntries[2] = {
    {false, "\216\251\227\122\225\134\216\246"}, // "自由表示" (free display)
    {false, "\214\305\222\350\225\134\216\246"}, // "固定表示" (fixed display)
};

b16 g_loadedBefore = false;

static MenuBox* s_systemMenu = NULL;

static void SystemMenuHandler(MenuBox* menu, i16 index, i16 event);
static b16 RunDisplayChoice(void);
static b16 RunQuitConfirm(void);

static __inline void OpenSystemMenu(SystemMenuEntry* entries, i16 count) {
    s_systemMenu = CreateMenuBox(s_systemMenu, 0x19, 2);
    MoveMenuBox(s_systemMenu, -8, -0x16);
    SetMenuItems(s_systemMenu, 9, entries, count, SystemMenuHandler);
}

i16 SaveGame(i16 slot) {
    FILE* fp;
    i16 errors;
    RecordMarkInLeader();
    GetSavePath(g_scratchBuffer, slot);
    fp = fopen(g_scratchBuffer, "wb");
    errors = WriteSaveHeader(fp);
    errors |= WriteEventFlags(fp);
    errors |= SaveFamiliarityCounts(fp);
    errors |= WriteBag(fp);
    errors |= WriteGemItems(fp);
    errors |= SavePlayTime(fp);
    errors |= WriteCharacters(fp);
    errors |= WriteFieldState(fp);
    errors |= SaveClock(fp);
    errors |= SaveAnalyzed(fp);
    errors |= WriteAutomapAreas(fp);
    errors |= WriteScriptVars(fp);
    errors |= SaveFieldMemory(fp);
    errors |= SaveScreenLayers(fp);
    fclose(fp);
    return errors;
}

i16 WriteSaveHeader(FILE* fp) {
    Character* leader = GetCharacter(0);
    u8 value;
    i16 floor;
    i16 failed;
    memset(g_scratchBuffer, 0, SAVE_TEXT_SIZE);
    FormatFullName(g_scratchBuffer, GetCharacterCore(leader));
    failed = SAVE_TEXT_SIZE - fwrite(g_scratchBuffer, 1, SAVE_TEXT_SIZE, fp);
    value = leader->core.level;
    failed |= 1 - fwrite(&value, 1, 1, fp);
    value = SAVE_FORMAT_VERSION;
    failed |= 1 - fwrite(&value, 1, 1, fp);
    memset(g_scratchBuffer, 0, SAVE_TEXT_SIZE);
    strcpy(g_scratchBuffer, GetAreaName());
    failed |= SAVE_TEXT_SIZE - fwrite(g_scratchBuffer, 1, SAVE_TEXT_SIZE, fp);
    floor = GetLevelFloor();
    failed |= 1 - fwrite(&floor, 2, 1, fp);
    return failed;
}

void RecordMarkInLeader(void) {
    CharacterCore* leader = GetRosterCharacter(ROSTER_LEADER);
    SetSavedMapPosition(
        &leader->markPosition,
        g_party.field.pos.area,
        g_party.field.pos.level,
        g_party.field.pos.x,
        g_party.field.pos.y,
        g_party.field.pos.direction
    );
}

i16 LoadGame(i16 slot, b16 keepField) {
    FILE* fp;
    i16 errors;
    i16 i;
    if (!keepField) {
        ResetFieldObjects();
        ResetFieldScene();
    }
    GetSavePath(g_scratchBuffer, slot);
    fp = fopen(g_scratchBuffer, "rb");
    if (!fp) {
        return 0;
    }
    errors = ReadSaveHeader(fp);
    errors |= ReadEventFlags(fp);
    errors |= LoadFamiliarityCounts(fp);
    errors |= ReadBag(fp);
    errors |= ReadGemItems(fp);
    errors |= LoadPlayTime(fp);
    errors |= LoadCharacters(fp);
    errors |= LoadFieldState(fp);
    errors |= LoadClock(fp);
    errors |= LoadAnalyzed(fp);
    errors |= LoadAutomapAreas(fp);
    errors |= ReadScriptVars(fp);
    errors |= LoadFieldMemory(fp);
    errors |= LoadScreenLayers(fp);
    fclose(fp);
    if (!g_loadedBefore) {
        g_party.field.pos.direction += 2;
        g_party.field.pos.direction &= 3;
        OffsetMapCoordFacing(
            &g_party.field.pos.x,
            &g_party.field.pos.y,
            g_party.field.pos.direction,
            0,
            -1
        );
    }
    CompactBag();
    for (i = 0; i < ROSTER_SIZE; i++) {
        CharacterCore* character = GetRosterCharacter(i);
        if (character) {
            character->equipGroup = ReadObjectRecordField(character->id, 0x20, 2);
            NormalizeEquipSlots(character);
        }
    }
    g_loadedBefore = false;
    RequestReturnToCurrentCell();
    return errors;
}

i16 ReadSaveHeader(FILE* fp) {
    u8 value;
    u16 word;
    i16 failed;
    failed = SAVE_TEXT_SIZE - fread(g_scratchBuffer, 1, SAVE_TEXT_SIZE, fp);
    failed |= 1 - fread(&value, 1, 1, fp);
    failed |= 1 - fread(&value, 1, 1, fp);
    failed |= SAVE_TEXT_SIZE - fread(g_scratchBuffer, 1, SAVE_TEXT_SIZE, fp);
    failed |= 1 - fread(&word, 2, 1, fp);
    if (failed) {
        return -1;
    }
    return SAVE_FORMAT_VERSION - value;
}

b16 RunSystemMenu(void) {
    i16 pick;

    switch (GetGamePhase()) {
        case MENU_STEP_OPEN:
            NextGamePhase();
            NextGamePhase();
            OpenSystemMenu(s_systemEntries, s_systemEntryCount);
            return false;
        case MENU_STEP_CLOSE:
            ReturnFromGameState();
            s_systemMenu = DestroyMenuBox(s_systemMenu);
            return false;
        case MENU_STEP_RUN:
            pick = RunMenu(s_systemMenu);
            if (pick == TEXT_EVENT_CANCEL) {
                PrevGamePhase();
            }
            if (pick > 0) {
                SetGamePhase(g_selectedObjectId + MENU_STEP_PICK_FIRST);
                s_systemMenu = DestroyMenuBox(s_systemMenu);
                return false;
            }
            break;
        case MENU_STEP_PICK_FIRST + SYSTEM_ROW_AUTO_MAPPING:
        case MENU_STEP_PICK_FIRST + SYSTEM_ROW_AUTO_NAVIGATION:
            return RunDisplayChoice();
        case MENU_STEP_PICK_FIRST + SYSTEM_ROW_QUIT:
            return RunQuitConfirm();
        case MENU_STEP_PICK_FIRST + SYSTEM_ROW_DEBUG:
            if (RunDebugMenu() < SUBSTATE_RUNNING) {
                SetGamePhase(MENU_STEP_CLOSE);
            }
            break;
    }
    return false;
}

static void SystemMenuHandler(MenuBox* menu, i16 index, i16 event) {
    i16 phase = GetGamePhase();
    SystemMenuEntry* entries = menu->items.systemTable;

    switch (event) {
        case MENU_EVENT_DESTROY:
            menu->items.systemTable = NULL;
            menu->itemCount = 0;
            break;
        case MENU_EVENT_BEGIN_PAGE:
            if (phase >= MENU_STEP_PICK_FIRST) {
                sprintf(
                    g_scratchBuffer,
                    "<SYSTEM> %s",
                    s_systemEntries[phase - MENU_STEP_PICK_FIRST].label
                );
            } else {
                sprintf(g_scratchBuffer, "<SYSTEM>");
            }
            AddMenuLine(menu->plane, g_scratchBuffer, TEXT_ATTR_DEFAULT, -1, MENU_LINE_DISABLED);
            break;
        case MENU_EVENT_ADD_ROW:
            if (TestModeFlags(MODE_WORLD_MAP) && entries[index].restricted) {
                AddMenuLine(
                    menu->plane,
                    entries[index].label,
                    TEXT_ATTR(TEXT_COLOR_RED, TEXT_COLOR_BLACK, TEXT_COLOR_BLACK),
                    index,
                    MENU_LINE_DISABLED
                );
            } else {
                AddMenuLine(
                    menu->plane,
                    entries[index].label,
                    TEXT_ATTR_FLAG1 | TEXT_ATTR(TEXT_COLOR_WHITE, TEXT_COLOR_RED, TEXT_COLOR_BLACK),
                    index,
                    MENU_LINE_NORMAL
                );
            }
            break;
    }
}

static b16 RunDisplayChoice(void) {
    i16 pick;

    switch (GetGameStep()) {
        case SYSTEM_CHOICE_OPEN:
            NextGameStep();
            OpenSystemMenu(s_displayEntries, 2);
            break;
        case SYSTEM_CHOICE_POLL:
            pick = RunMenu(s_systemMenu);
            if (pick == TEXT_EVENT_NONE) {
                break;
            }
            if (pick == TEXT_EVENT_CANCEL) {
                SetGamePhase(MENU_STEP_OPEN);
            } else {
                if (GetGamePhase() == MENU_STEP_PICK_FIRST + SYSTEM_ROW_AUTO_MAPPING) {
                    g_party.status.automapFixed = g_selectedObjectId;
                } else {
                    g_party.status.navigationFixed = g_selectedObjectId;
                }
                g_fieldRedrawRequest = true;
                SetGamePhase(MENU_STEP_CLOSE);
            }
            s_systemMenu = DestroyMenuBox(s_systemMenu);
            return false;
    }
    return false;
}

static b16 RunQuitConfirm(void) {
    i16 pick;

    switch (GetGameStep()) {
        case SYSTEM_CHOICE_OPEN:
            NextGameStep();
            OpenSystemMenu(s_quitEntries, 2);
            break;
        case SYSTEM_CHOICE_POLL:
            pick = RunMenu(s_systemMenu);
            if (pick == TEXT_EVENT_NONE) {
                break;
            }
            if (pick == TEXT_EVENT_CANCEL) {
                SetGamePhase(MENU_STEP_OPEN);
            } else {
                if (g_selectedObjectId == 0) {
                    g_quitRequest = 1;
                    g_fieldRedrawRequest = true;
                }
                SetGamePhase(MENU_STEP_CLOSE);
            }
            s_systemMenu = DestroyMenuBox(s_systemMenu);
            return false;
    }
    return false;
}

i16 ReadSaveSummary(i16 slot, i16 field) {
    FILE* fp;
    u8 value;
    i16 floor;
    GetSavePath(g_scratchBuffer, slot);
    fp = fopen(g_scratchBuffer, "rb");
    if (fp == NULL) {
        return -1;
    }
    fread(g_scratchBuffer, 1, SAVE_TEXT_SIZE, fp);
    if (field != SAVE_SUMMARY_NAME) {
        fread(&value, 1, 1, fp);
        sprintf(g_scratchBuffer, "LV %2d", value);
        if (field != SAVE_SUMMARY_LEVEL) {
            fread(&value, 1, 1, fp);
            fread(g_scratchBuffer, 1, SAVE_TEXT_SIZE, fp);
            if (field != SAVE_SUMMARY_AREA) {
                fread(&floor, 2, 1, fp);
                if (floor < 0) {
                    sprintf(g_scratchBuffer, "B%1d", -floor);
                } else if (floor > 0) {
                    sprintf(g_scratchBuffer, "%1dF", floor);
                } else {
                    g_scratchBuffer[0] = 0;
                }
            }
        }
    }
    fclose(fp);
    return slot;
}
