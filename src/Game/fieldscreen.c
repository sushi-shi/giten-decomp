#include <rva.h>

#include <File/DataFile.h>
#include <File/DataFileKind.h>
#include <File/DataTableId.h>
#include <Game/AreaMap.h>
#include <Game/Automap.h>
#include <Game/AutomapData.h>
#include <Game/BagItems.h>
#include <Game/Condition.h>
#include <Game/Field.h>
#include <Game/FieldHud.h>
#include <Game/FieldMain.h>
#include <Game/FieldScreen.h>
#include <Game/FieldSight.h>
#include <Game/FieldSupport.h>
#include <Game/FieldView.h>
#include <Game/GameState.h>
#include <Game/InfoBar.h>
#include <Game/ItemUse.h>
#include <Game/ObjectRecordId.h>
#include <Game/PartyPick.h>
#include <Game/SceneHotspot.h>
#include <Game/StateStack.h>
#include <Game/TreasureBox.h>
#include <Game/WorldMap.h>
#include <Gfx/Blit.h>
#include <Gfx/Scene.h>
#include <Gfx/ScreenDimensions.h>
#include <Gfx/ScreenLayer.h>
#include <Gfx/ScreenMode.h>
#include <Gfx/ScreenSave.h>
#include <Gfx/VideoState.h>
#include <Gfx/Vram.h>
#include <Input/Mouse.h>
#include <Mem/Alloc.h>
#include <Mem/Handle.h>
#include <Platform/GameCalls.h>
#include <Script/EventFlags.h>
#include <Script/OwnedFlag.h>
#include <Script/ScenarioFlag.h>
#include <Sound/Sound.h>
#include <Text/Font.h>
#include <Text/TextBand.h>
#include <Ui/FieldMenus.h>
#include <Ui/Hotspot.h>
#include <Ui/Message.h>
#include <Util/Range.h>
#include <Util/Scratch.h>
#include <Util/WordList.h>

#include <stddef.h>
#include <string.h>

static i16 s_viewY = 0;

static MapCoord s_roomSize = {0};

static b16 s_encounterPending = false;

static i16 s_viewX = 0;

static b16 s_objectsHidden = false;

static b16 s_areaPaletteOn = false;

static i16 s_viewHold = 0;

static u32 s_fieldImage = 0;

static u32 s_backdropImage = 0;

static u32 s_effectFrames = 0;

static u32 s_overlayImage = 0;

static void* s_backdropBlock = NULL;

static i32 s_fieldMessages = 0;

static i32 s_savedCursor = 0;

i16 g_viewX;

i16 g_viewY;

i16 g_viewReset;

static i16 s_cursorCellX = -1;

static i16 s_cursorCellY = -1;

static i16 s_effectFramesKey = -1;

static i16 s_effectBackdropKey = -1;

static i16 s_cursorStates[2] = {-1, -1};

static struct {
    Panel panel;
    PanelRow more[6];
} s_worldPanel = {
    {PANEL_HELD_BUTTON_INPUT, 0, 0, 7, 0, 0, 0, {0}, {{0, 0, 0, WorldRowHandler}}},
    {{0, 1, 0, WorldRowHandler},
     {0, 2, 0, WorldRowHandler},
     {0, 3, 0, WorldRowHandler},
     {0, 4, 0, WorldRowHandler},
     {0, 5, 0, WorldRowHandler},
     {0, 6, 0, WorldRowHandler}},
};

static const i16 s_panelValues[9] = {6, 2, 4, 3, 5, 1, 6, 0, 4};

static WorldMapBlock s_worldBlocks[MAP_SCREEN_COUNT] = {
    {0, -1},
    {0, -1},
    {0, -1},
    {0, -1},
    {0, -1},
    {0, -1},
};

i16 g_worldMapOverlayFlags[89] = {
    false, false, false, false, false, false, false, false, false, false, true,  false, false,
    false, false, false, false, false, true,  true,  false, false, false, false, false, false,
    false, true,  true,  false, false, false, false, false, false, false, false, false, false,
    false, false, false, false, false, true,  true,  false, false, false, false, false, false,
    true,  true,  false, false, false, false, false, true,  true,  false, false, false, false,
    false, false, true,  true,  false, false, false, false, false, false, false, true,  true,
    true,  false, false, false, false, false, false, false, false, false, true,
};

static struct {
    Panel panel;
    PanelRow more[FIELD_PANEL_ROW_COUNT - 1];
} s_fieldPanel = {
    {0, 0, 0, FIELD_PANEL_ROW_COUNT, 0, 0, 0, {0}, {{0, 5, 0, ReorderRowHandler}}},
    {
        {0, 8, 0, StatusRowHandler},
        {0, 3, 0, SkillRowHandler},
        {0, 2, 0, ItemRowHandler},
        {0, 4, 0, DdsRowHandler},
        {0, 0, 0, FightRowHandler},
        {0, 1, 0, TalkRowHandler},
        {0, 7, 0, MappingRowHandler},
        {0, 6, 0, MenuRowHandler},
    },
};

static struct {
    Panel panel;
    PanelRow more[1];
} s_commandPanel = {
    {0, 0, 0, 2, 0, 0, 0, {0}, {{PANEL_INPUT_DISABLED, 2, 0, NULL}}},
    {{0, 1, 0, CommandRowHandler}},
};

i16 ExchangeViewHold(i16 hold) {
    i16 old = s_viewHold;
    s_viewHold = hold;
    return old;
}

void RequestFieldRefresh(void) {
    g_fieldRedrawRequest = true;
    RedrawFieldView();
}

void RefreshFieldScene(void) {
    RequestFieldRefresh();
    RebuildViewScene();
}

b16 PrepareFieldRedraw(i16 force) {
    if (!g_fieldRedrawRequest && !force) {
        UpdateInfoBar();
        return false;
    }
    g_fieldRedrawRequest = true;
    ClearMaskView();
    ResetMask(true);
    if (!s_viewHold) {
        RebuildFieldView();
        return true;
    }
    ClearSceneHotspots();
    g_viewX = g_party.field.pos.x;
    g_viewY = g_party.field.pos.y;
    g_viewFacing = g_party.field.pos.direction;
    g_viewReset = 0;
    return true;
}

b16 UpdateFieldScreen(i16 force) {
    if (PrepareFieldRedraw(force)) {
        SetInfoBarLayout(0);
        RefreshStatusPanel(1);
        return RedrawScreen(1, 0);
    }
    return false;
}

void ResetWorldCursorCell(void) {
    s_cursorCellX = s_cursorCellY = -1;
}

void FreeFieldImage(void) {
    s_fieldImage = ResetCachedImageHandle(s_fieldImage);
}

void TrackWorldMapCursor(i16 layer) {
    MapCoord cell;
    if (!(g_mousePosition.buttons & MOUSE_RIGHT_DOWN)) {
        return;
    }
    cell = GetMouseWorldCell();
    if (!IsWorldCellInMap(cell.x, cell.y)) {
        return;
    }
    if (s_cursorCellX == cell.x && s_cursorCellY == cell.y) {
        return;
    }
    g_mouseRightClick = MOUSE_CLICK_NONE;
    if (g_mousePosition.x >= 0 && g_mousePosition.x < SCREEN_WIDTH && g_mousePosition.y >= 0
        && g_mousePosition.y < VIEW_HEIGHT) {
        DrawWorldMapPreview(g_mousePosition.x, g_mousePosition.y, layer);
        s_cursorCellX = cell.x;
        s_cursorCellY = cell.y;
    }
}

MapCoord GetMouseTravelCell(void) {
    i16 x = g_mousePosition.x;
    i16 y = g_mousePosition.y;
    MapCoord cell;

    ScreenToAutomapCell(&x, &y);
    cell.x = x + s_cursorCellX;
    cell.y = y + s_cursorCellY;
    return cell;
}

b16 CanOpenAutomap(void) {
    CharacterCore* character;
    if (IsCellCommandBlocked(g_party.field.pos.x, g_party.field.pos.y) == true) {
        return false;
    }
    character = GetCharacterCore(GetCharacterById(HUMAN_KATSURAGI));
    if (character != NULL && !GetPickBlockingCondition(GetCharacterConditions(character))) {
        return true;
    }
    character = GetCharacterCore(GetCharacterById(HUMAN_YAMASE));
    if (character != NULL && !GetPickBlockingCondition(GetCharacterConditions(character))) {
        return true;
    }
    character = GetCharacterCore(GetCharacterById(HUMAN_KIRISHIMA));
    if (character != NULL && !GetPickBlockingCondition(GetCharacterConditions(character))) {
        return true;
    }
    return false;
}

i16 ReorderRowHandler(PanelRow* row, i16 value, i16 op) {
    if (ApplyRowCheck(row, value, op)) {
        PlaySoundEffect(1);
        PushGameState(GAME_STATE_PARTY_REORDER);
    }
    return value;
}

i16 StatusRowHandler(PanelRow* row, i16 value, i16 op) {
    if (ApplyRowCheck(row, value, op)) {
        PlaySoundEffect(1);
        PushGameState(GAME_STATE_STATUS);
    }
    return value;
}

i16 SkillRowHandler(PanelRow* row, i16 value, i16 op) {
    if (ApplyRowCheck(row, value, op)) {
        PlaySoundEffect(1);
        PushGameState(GAME_STATE_FIELD_SKILL_USE);
    }
    return value;
}

i16 ItemRowHandler(PanelRow* row, i16 value, i16 op) {
    static char cannotAct[] =
        "[ITEM] "
        "\216g\227p\202\305\202\253\202\351\220l\202\252\213\217\202\334\202\271\202\361";
    static char noItems[] =
        "[ITEM] \203A\203C\203e\203\200\202\252\227L\202\350\202\334\202\271\202\361";

    if (ApplyRowCheck(row, value, op)) {
        if (CanHumanMemberAct()) {
            if (CountBagEntries()) {
                PlaySoundEffect(1);
                PushGameState(GAME_STATE_ITEM_USE);
            } else {
                ClearPanelRowCheck(row);
                ShowMessage(noItems, -1);
            }
        } else {
            ClearPanelRowCheck(row);
            ShowMessage(cannotAct, -1);
        }
    }
    return value;
}

b16 CanHumanMemberAct(void) {
    i16 i;
    CharacterCore* character;
    for (i = 0; i < PARTY_SIZE; i++) {
        character = GetPartyCharacter(i);
        if (character != NULL && IsHumanCharacter(character)
            && !GetPickBlockingCondition(GetCharacterConditions(character))) {
            return true;
        }
    }
    return false;
}

i16 DdsRowHandler(PanelRow* row, i16 value, i16 op) {
    if (ApplyRowCheck(row, value, op)) {
        if (CanOpenAutomap()) {
            if (IsEventFlagSet(EVENT_FLAG_BANK_OWNED, OWNED_DDS_V1_0)) {
                ClearPanelRowCheck(row);
                ShowMessage(
                    "[DDS] "
                    "DDS\202\360\217\212\216\235\202\265\202\304\202\242\202\334\202\271\202\361",
                    -1
                );
            } else {
                PlaySoundEffect(1);
                PushGameState(GAME_STATE_DDS_MENU);
            }
        } else {
            ClearPanelRowCheck(row);
        }
    }
    return value;
}

i16 FightRowHandler(PanelRow* row, i16 value, i16 op) {
    if (ApplyRowCheck(row, value, op)) {
        if (!CountHotspotsOfKind(SCENE_HOTSPOT_OBJECT, false)) {
            ClearPanelRowCheck(row);
            ShowMessage(
                "[FIGHT] \220\355\202\244\221\212\216\350\202\252\213\217\202\334\202\271\202\361",
                -1
            );
            return value;
        }
        if (!g_fieldBattleActive) {
            PlaySoundEffect(1);
            PlayMusic(0xd, true);
        }
        g_fieldBattleActive = true;
        ResetPartyTurnState();
    }
    return value;
}

i16 TalkRowHandler(PanelRow* row, i16 value, i16 op) {
    if (ApplyRowCheck(row, value, op)) {
        if (CanOpenAutomap()) {
            if (!CountHotspotsOfKind(SCENE_HOTSPOT_OBJECT, false)) {
                ClearPanelRowCheck(row);
                ShowMessage(
                    "[TALK] \211\357\230b\221\212\216\350\202\252\213\217\202\334\202\271\202\361",
                    -1
                );
            } else if (IsEventFlagSet(EVENT_FLAG_BANK_OWNED, OWNED_DCS_V1_0)
                       && IsEventFlagSet(EVENT_FLAG_BANK_OWNED, OWNED_DCS_MABUDACHI)) {
                ClearPanelRowCheck(row);
                ShowMessage(
                    "[TALK] "
                    "DCS\202\360\217\212\216\235\202\265\202\304\202\242\202\334\202\271\202\361",
                    -1
                );
            } else {
                PlaySoundEffect(1);
                ResetPartyTurnState();
                CloseFieldWindows();
                RequestTalk();
            }
        } else {
            ClearPanelRowCheck(row);
        }
    }
    return value;
}

i16 MappingRowHandler(PanelRow* row, i16 value, i16 op) {
    if (ApplyRowCheck(row, value, op)) {
        if (CanOpenAutomap()) {
            if (IsEventFlagSet(EVENT_FLAG_BANK_OWNED, OWNED_MAPPING_AMS)) {
                ClearPanelRowCheck(row);
                ShowMessage(
                    "[MAPPING] "
                    "AMS\202\360\217\212\216\235\202\265\202\304\202\242\202\334\202\271\202\361",
                    -1
                );
            } else {
                PlaySoundEffect(1);
                PushGameState(GAME_STATE_AUTOMAP);
            }
        } else {
            ClearPanelRowCheck(row);
        }
    }
    return value;
}

i16 MenuRowHandler(PanelRow* row, i16 value, i16 op) {
    if (ApplyRowCheck(row, value, op)) {
        PlaySoundEffect(1);
        PushGameState(GAME_STATE_SYSTEM_MENU);
    }
    return value;
}

void SetFieldPanelImage(u32 image) {
    s_fieldPanel.panel.image = image;
}

b32 RunFieldPanelRowAndChangeFlags(i16 row, i32 checkCommand, u16 clearMask, u16 setMask) {
    b32 wasChecked = TestFlagBits(&GetPanelRow(&s_fieldPanel.panel, row)->flags, PANEL_ROW_CHECKED);
    RunPanelRow(&s_fieldPanel.panel, row, checkCommand == BIT_CHANGE_SET);
    ClearFlagBits(&GetPanelRow(&s_fieldPanel.panel, row)->flags, clearMask);
    SetFlagBits(&GetPanelRow(&s_fieldPanel.panel, row)->flags, setMask);
    return wasChecked;
}

b32 ExchangeFieldPanelRowChecked(i16 row, i16 checked) {
    b32 wasChecked = IsPanelRowChecked(&s_fieldPanel.panel, row);
    SetPanelRowFlags(&s_fieldPanel.panel, row, PANEL_ROW_CHECKED, checked);
    return wasChecked;
}

b32 IsFieldPanelRowChecked(i16 row) {
    return TestFlagBits(&GetPanelRow(&s_fieldPanel.panel, row)->flags, PANEL_ROW_CHECKED);
}

void SetFieldMenuMode(i16 mode) {
    SetPanelRowFlags(&s_fieldPanel.panel, FIELD_PANEL_ROW_REORDER, PANEL_INPUT_DISABLED, false);
    SetPanelRowFlags(&s_fieldPanel.panel, FIELD_PANEL_ROW_STATUS, PANEL_INPUT_DISABLED, false);
    SetPanelRowFlags(&s_fieldPanel.panel, FIELD_PANEL_ROW_MENU, PANEL_INPUT_DISABLED, false);
    SetPanelRowFlags(&s_fieldPanel.panel, FIELD_PANEL_ROW_DDS, PANEL_INPUT_DISABLED, false);
    switch (mode) {
        case FIELD_MENU_ALL:
            SetPanelRowFlags(
                &s_fieldPanel.panel,
                FIELD_PANEL_ROW_SKILL,
                PANEL_INPUT_DISABLED,
                false
            );
            SetPanelRowFlags(
                &s_fieldPanel.panel,
                FIELD_PANEL_ROW_ITEM,
                PANEL_INPUT_DISABLED,
                false
            );
            SetPanelRowFlags(
                &s_fieldPanel.panel,
                FIELD_PANEL_ROW_FIGHT,
                PANEL_INPUT_DISABLED,
                false
            );
            SetPanelRowFlags(
                &s_fieldPanel.panel,
                FIELD_PANEL_ROW_TALK,
                PANEL_INPUT_DISABLED,
                false
            );
            SetPanelRowFlags(
                &s_fieldPanel.panel,
                FIELD_PANEL_ROW_MAPPING,
                PANEL_INPUT_DISABLED,
                false
            );
            break;
        case FIELD_MENU_NO_SKILL_ITEM_FIGHT:
            SetPanelRowFlags(
                &s_fieldPanel.panel,
                FIELD_PANEL_ROW_SKILL,
                PANEL_INPUT_DISABLED,
                true
            );
            SetPanelRowFlags(&s_fieldPanel.panel, FIELD_PANEL_ROW_ITEM, PANEL_INPUT_DISABLED, true);
            SetPanelRowFlags(
                &s_fieldPanel.panel,
                FIELD_PANEL_ROW_FIGHT,
                PANEL_INPUT_DISABLED,
                true
            );
            SetPanelRowFlags(
                &s_fieldPanel.panel,
                FIELD_PANEL_ROW_TALK,
                PANEL_INPUT_DISABLED,
                false
            );
            SetPanelRowFlags(
                &s_fieldPanel.panel,
                FIELD_PANEL_ROW_MAPPING,
                PANEL_INPUT_DISABLED,
                false
            );
            break;
        case FIELD_MENU_NO_FIGHT_TALK_MAPPING:
            SetPanelRowFlags(
                &s_fieldPanel.panel,
                FIELD_PANEL_ROW_SKILL,
                PANEL_INPUT_DISABLED,
                false
            );
            SetPanelRowFlags(
                &s_fieldPanel.panel,
                FIELD_PANEL_ROW_ITEM,
                PANEL_INPUT_DISABLED,
                false
            );
            SetPanelRowFlags(
                &s_fieldPanel.panel,
                FIELD_PANEL_ROW_FIGHT,
                PANEL_INPUT_DISABLED,
                true
            );
            SetPanelRowFlags(&s_fieldPanel.panel, FIELD_PANEL_ROW_TALK, PANEL_INPUT_DISABLED, true);
            SetPanelRowFlags(
                &s_fieldPanel.panel,
                FIELD_PANEL_ROW_MAPPING,
                PANEL_INPUT_DISABLED,
                true
            );
            break;
        case FIELD_MENU_NO_SKILL_ITEM_FIGHT_MAPPING:
            SetPanelRowFlags(
                &s_fieldPanel.panel,
                FIELD_PANEL_ROW_SKILL,
                PANEL_INPUT_DISABLED,
                true
            );
            SetPanelRowFlags(&s_fieldPanel.panel, FIELD_PANEL_ROW_ITEM, PANEL_INPUT_DISABLED, true);
            SetPanelRowFlags(
                &s_fieldPanel.panel,
                FIELD_PANEL_ROW_FIGHT,
                PANEL_INPUT_DISABLED,
                true
            );
            SetPanelRowFlags(
                &s_fieldPanel.panel,
                FIELD_PANEL_ROW_TALK,
                PANEL_INPUT_DISABLED,
                false
            );
            SetPanelRowFlags(
                &s_fieldPanel.panel,
                FIELD_PANEL_ROW_MAPPING,
                PANEL_INPUT_DISABLED,
                true
            );
            break;
    }
}

void TalkCommand(void) {
    if (!CanOpenAutomap()) {
        return;
    }
    if (IsEventFlagSet(EVENT_FLAG_BANK_OWNED, OWNED_DCS_V1_0)
        && IsEventFlagSet(EVENT_FLAG_BANK_OWNED, OWNED_DCS_MABUDACHI)) {
        ShowMessage(
            "[TALK] DCS\202\360\217\212\216\235\202\265\202\304\202\242\202\334\202\271\202\361",
            -1
        );
        return;
    }
    PlaySoundEffect(1);
    ResetPartyTurnState();
    CloseFieldWindows();
    RequestTalk();
}

void FightCommand(i16 id) {
    if (!CountFieldObjects()) {
        ShowMessage(
            "[FIGHT] \220\355\202\244\221\212\216\350\202\252\213\217\202\334\202\271\202\361",
            -1
        );
        return;
    }
    if (!g_fieldBattleActive) {
        PlaySoundEffect(1);
        PlayMusic(0xd, true);
        ResetPartyTurnState();
    }
    g_fieldBattleActive = true;
    SetMemberPickRole(id, PICK_ROLE_ATTACK);
}

void GunCommand(i16 id) {
    if (!CountFieldObjects()) {
        ShowMessage(
            "[GUN] \220\355\202\244\221\212\216\350\202\252\213\217\202\334\202\271\202\361",
            -1
        );
        return;
    }
    if (!g_fieldBattleActive) {
        PlaySoundEffect(1);
        PlayMusic(0xd, true);
        ResetPartyTurnState();
    }
    g_fieldBattleActive = true;
    SetMemberPickRole(id, PICK_ROLE_GUN);
}

void SkillCommand(i16 id) {
    if (CountFieldObjects()) {
        if (!g_fieldBattleActive) {
            PlaySoundEffect(1);
            PlayMusic(0xd, true);
        }
        g_fieldBattleActive = true;
        PlaySoundEffect(1);
        SetMemberPickRole(id, PICK_ROLE_MAGIC);
        return;
    }
    PlaySoundEffect(1);
    PushGameState(GAME_STATE_FIELD_SKILL_USE);
    SetFieldSkillUser(id);
}

void ItemCommand(i16 id) {
    if (CountFieldObjects()) {
        if (!g_fieldBattleActive) {
            PlaySoundEffect(1);
            PlayMusic(0xd, true);
        }
        g_fieldBattleActive = true;
        PlaySoundEffect(1);
        SetMemberPickRole(id, PICK_ROLE_ITEM);
        return;
    }
    if (!CanMemberAct(id)) {
        ShowMessage(
            "[ITEM] "
            "\203A\203C\203e\203\200\202\360\216g\227p\202\305\202\253\202\334\202\271\202\361",
            -1
        );
        return;
    }
    if (CountBagEntries()) {
        PlaySoundEffect(1);
        PushGameState(GAME_STATE_ITEM_USE);
        SetUseMemberId(id);
        return;
    }
    ShowMessage("[ITEM] \203A\203C\203e\203\200\202\252\227L\202\350\202\334\202\271\202\361", -1);
}

b16 CanMemberAct(i16 id) {
    i16 i;
    CharacterCore* character;
    for (i = 0; i < PARTY_SIZE; i++) {
        character = GetPartyCharacter(i);
        if (character != NULL && character->id == id) {
            if (!IsHumanCharacter(character)) {
                return false;
            }
            if (!GetPickBlockingCondition(GetCharacterConditions(character))) {
                return true;
            }
        }
    }
    return false;
}

void DefenceCommand(i16 id) {
    if (!CountFieldObjects()) {
        ShowMessage(
            "[DEFENCE] \220\355\202\244\221\212\216\350\202\252\213\217\202\334\202\271\202\361",
            -1
        );
        return;
    }
    if (!g_fieldBattleActive) {
        PlaySoundEffect(1);
        PlayMusic(0xd, true);
        ResetPartyTurnState();
    }
    g_fieldBattleActive = true;
    SetMemberPickRole(id, PICK_ROLE_DEFENCE);
}

void ReturnCommand(i16 id) {
    PlaySoundEffect(1);
    SetMemberPickRole(id, PICK_ROLE_RETURN);
}

void DdsCommand(void) {
    if (!CanOpenAutomap()) {
        return;
    }
    if (IsEventFlagSet(EVENT_FLAG_BANK_OWNED, OWNED_DDS_V1_0)) {
        ShowMessage(
            "[DDS] DDS\202\360\217\212\216\235\202\265\202\304\202\242\202\334\202\271\202\361",
            -1
        );
        return;
    }
    PlaySoundEffect(1);
    PushGameState(GAME_STATE_DDS_MENU);
}

void StatusCommand(void) {
    PlaySoundEffect(1);
    PushGameState(GAME_STATE_STATUS);
}

void SetEncounterPending(void) {
    PlaySoundEffect(1);
    s_encounterPending = true;
}

void ClearEncounterPending(void) {
    s_encounterPending = false;
}

i16 GetEncounterPending(void) {
    return s_encounterPending;
}

void OpenFieldMenu(void) {
    PlaySoundEffect(1);
    PushGameState(GAME_STATE_SYSTEM_MENU);
}

void OpenAutomap(void) {
    if (!CanOpenAutomap()) {
        return;
    }
    if (IsEventFlagSet(EVENT_FLAG_BANK_OWNED, OWNED_MAPPING_AMS)) {
        ShowMessage(
            "[MAPPING] AMS\202\360\217\212\216\235\202\265\202\304\202\242\202\334\202\271\202\361",
            -1
        );
        return;
    }
    PlaySoundEffect(1);
    PushGameState(GAME_STATE_AUTOMAP);
}

b16 CanCharacterOpenAutomap(CharacterCore* character) {
    if (IsCellCommandBlocked(g_party.field.pos.x, g_party.field.pos.y) != true && character != NULL
        && (character->id == HUMAN_KATSURAGI || character->id == HUMAN_YAMASE
            || character->id == HUMAN_KIRISHIMA)
        && !GetPickBlockingCondition(GetCharacterConditions(character))) {
        return true;
    }
    return false;
}

i16 GetFieldBattleActive(void) {
    return g_fieldBattleActive;
}

void RevealAutomapRoom(i16 x, i16 y) {
    s_roomSize = GetAreaSize(g_party.field.pos.level);
    RevealAutomapCells(x, y);
}

static i16 MarkAutomapRowSpan(i16* x, i16 y);
static b16 CanRevealAutomapSouth(i16 x, i16 y);
static b16 CanRevealAutomapNorth(i16 x, i16 y);

void RevealAutomapCells(i16 x, i16 y) {
    i16 left = x;
    i16 right = MarkAutomapRowSpan(&left, y);
    i16 cell;
    for (cell = left; cell <= right; ++cell) {
        if (CanRevealAutomapSouth(cell, y)) {
            RevealAutomapCells(cell, y + 1);
        }
        if (CanRevealAutomapNorth(cell, y)) {
            RevealAutomapCells(cell, y - 1);
        }
    }
}

static i16 MarkAutomapRowSpan(i16* x, i16 y) {
    i16 right = *x;
    i16 next;
    i16 previous;
    i16 wall;
    if (right < s_roomSize.x) {
        next = right + 1;
        while (right < s_roomSize.x) {
            MarkAutomapCell(g_party.field.pos.area, g_party.field.pos.level, right, y);
            wall = GetMapWallKind(right, y, VIEW_EAST);
            if (WallStops(wall, WALL_STOP_MOVEMENT) || next >= s_roomSize.x
                || !IsRoomCell(next, y)) {
                break;
            }
            ++right;
            ++next;
        }
    }
    while (*x >= 0) {
        MarkAutomapCell(g_party.field.pos.area, g_party.field.pos.level, *x, y);
        wall = GetMapWallKind(*x, y, VIEW_WEST);
        if (WallStops(wall, WALL_STOP_MOVEMENT)) {
            break;
        }
        previous = *x;
        --previous;
        if (previous < 0 || !IsRoomCell(previous, y)) {
            break;
        }
        --*x;
    }
    return right;
}

static b16 CanRevealAutomapSouth(i16 x, i16 y) {
    i16 wall = GetMapWallKind(x, y, VIEW_SOUTH);
    if (WallStops(wall, WALL_STOP_MOVEMENT)) {
        return false;
    }
    ++y;
    if (y >= s_roomSize.y) {
        return false;
    }
    if (!IsRoomCell(x, y)) {
        return false;
    }
    return IsAutomapCellHidden(x, y, g_party.field.pos.area, g_party.field.pos.level) != 0;
}

static b16 CanRevealAutomapNorth(i16 x, i16 y) {
    i16 wall = GetMapWallKind(x, y, VIEW_NORTH);
    if (WallStops(wall, WALL_STOP_MOVEMENT)) {
        return false;
    }
    --y;
    if (y < 0) {
        return false;
    }
    if (!IsRoomCell(x, y)) {
        return false;
    }
    return IsAutomapCellHidden(x, y, g_party.field.pos.area, g_party.field.pos.level) != 0;
}

void ResetFieldCursors(void) {
    s_cursorStates[0] = s_cursorStates[1] = -1;
}

void FieldScreenNop(i16 unused) {}

void LoadCommandMenuImage(void) {
    s_commandPanel.panel.image = LoadMenuImage(0x11);
}

void FreeCommandMenuImage(void) {
    s_commandPanel.panel.image = ResetCachedImageHandle(s_commandPanel.panel.image);
}

b16 ExchangeCommandRowHitTestSkip(b16 skipped) {
    b16 wasSkipped = TestPanelRowFlags(&s_commandPanel.panel, 1, PANEL_SKIP_HIT_TEST);
    SetPanelRowFlags(&s_commandPanel.panel, 1, PANEL_SKIP_HIT_TEST, skipped);
    return wasSkipped;
}

b16 ExchangeCommandRowChecked(b16 checked) {
    b16 wasChecked = TestPanelRowFlags(&s_commandPanel.panel, 1, PANEL_ROW_CHECKED);
    SetPanelRowFlags(&s_commandPanel.panel, 1, PANEL_ROW_CHECKED, checked);
    return wasChecked;
}

i16 CommandRowHandler(PanelRow* row, i16 value, i16 op) {
    ApplyRowCheck(row, value, op);
    return value;
}

u32 LoadMenuImage(i16 id) {
    return 0;
}

i16 GetPanelRowId(PanelRow* row) {
    return row->id;
}

MapCoord GetPanelSize(Panel* panel) {
    MapCoord coord;
    coord.x = 0;
    coord.y = 0;
    return coord;
}

void DrawPanel(Panel* panel, i16* cell, i16 mode) {
    i16 row;
    if (mode < 0 || (panel->flags & PANEL_HIDDEN)) {
        return;
    }
    if (cell != NULL) {
        *cell = GetPanelTextCell(panel);
    }
    for (row = 0; row < GetPanelRowCount(panel); ++row) {
        DrawPanelRow(panel, panel->x, panel->y, row, mode);
    }
}

void DrawPanelRow(Panel* panel, i16 x, i16 y, i16 row, i16 mode) {
    i16 id;
    if (!IsPanelRowHidden(panel, row)) {
        id = GetPanelRowId(GetPanelRow(panel, row));
        HighlightHotspot(mode, id, 0);
    }
}

void ClearPanel(Panel* panel, i16* cell) {
    i16 i;
    if (panel->flags & PANEL_HIDDEN) {
        return;
    }
    if (cell != NULL) {
        *cell = GetPanelTextCell(panel);
    }
    for (i = 0; i < GetPanelRowCount(panel); i++) {
        ClearPanelRow(panel, panel->x, panel->y, i);
    }
}

void ClearPanelRow(Panel* panel, i16 x, i16 y, i16 row) {
    i16 id;
    if (!IsPanelRowHidden(panel, row)) {
        id = GetPanelRowId(GetPanelRow(panel, row));
        HighlightHotspot(0, id, 0);
    }
}

i16 HitTestPanelRow(Panel* panel, i16 id, i16 x, i16 y, u16 flags) {
    return HitTestHotspot(id, x, y, flags & 1);
}

b16 ExchangeObjectsHidden(b16 hidden) {
    b16 old = s_objectsHidden;
    s_objectsHidden = hidden;
    return old;
}

i16 GetObjectsHidden(void) {
    return s_objectsHidden;
}

void UpdateAreaPalette(void) {
    if (IsDarkCell(g_party.field.pos.x, g_party.field.pos.y)) {
        SetAreaPaletteMode(CELL_PALETTE_DARK);
        s_areaPaletteOn = true;
        return;
    }
    if (s_areaPaletteOn) {
        SetAreaPaletteMode(CELL_PALETTE_NORMAL);
        s_areaPaletteOn = false;
    }
}

void UpdateViewPalette(void) {
    i16 y;
    i16 x;
    i16 direction;
    x = g_party.field.pos.x;
    y = g_party.field.pos.y;
    direction = TurnDirection(g_party.field.pos.direction, g_party.field.moveCommand);
    StepMapCoordBy(&x, &y, direction, 0, -1);
    if (IsDarkCell(x, y)) {
        SetViewPaletteMode(CELL_PALETTE_DARK);
        return;
    }
    SetViewPaletteMode(CELL_PALETTE_NORMAL);
}

void RedrawFieldViewAt(VideoPlane* header, i16 unused);

b16 RebuildFieldView(void) {
    RevealAreaMapAt(g_party.field.pos.x, g_party.field.pos.y);
    ClearDrawTable();
    ClearSceneHotspots();
    RedrawFieldViewAt(GetPlaneHeader(0), 0);
    s_objectsHidden = false;
    return true;
}

void RedrawFieldViewAt(VideoPlane* header, i16 unused) {
    RedrawFieldAt(g_party.field.pos.x, g_party.field.pos.y, g_party.field.pos.direction);
}

void FreeEffectFrames(void) {
    s_effectFramesKey = -1;
    s_effectFrames = ResetCachedImageHandle(s_effectFrames);
}

void FreeEffectBackdrop(void) {
    s_effectBackdropKey = -1;
    s_backdropBlock = FreeBlock(s_backdropBlock);
    s_backdropImage = ResetCachedImageHandle(s_backdropImage);
}

void SelectEffectImages(i16 frames, i16 backdrop) {
    frames += 0x1400;
    if (s_effectFramesKey != frames) {
        FreeEffectFrames();
        s_effectFramesKey = frames;
        backdrop += 0x1300;
        if (s_effectBackdropKey != backdrop) {
            FreeEffectBackdrop();
            s_effectBackdropKey = backdrop;
        }
    }
}

i16 AreObjectsHidden(i16 view, i16 across, i16 along, i16 side) {
    return GetObjectsHidden();
}

void PlayWallEffect(void) {
    i16 i;
    RunPartyPicker(PARTY_PICKER_COMMAND_CLOSE);
    PlaySoundEffect(6);
    for (i = 0; i < 10; i += 2) {
        DrawImageFrame(GetPlaneViewport(0), s_effectFrames, i, 0, 0, 0, 0, 0, 1);
    }
}

void LoadFieldMessages(void) {
    FILE* fp = OpenDataFile(DATA_TABLE_FIELD_MESSAGES, DATA_FILE_TABLE, 0);
    s_fieldMessages = ReadCryptHandle(fp);
    CloseDataFile(fp);
}

void UpdateFieldHud(i16 x, i16 y, i16 direction) {
    i16 left;
    i16 right;
    i16 center;
    i16 leftBlocked;
    i16 rightBlocked;
    i16 along;
    i16 scan;
    i16 code;
    MapCoord origin;
    MapCoord cell;
    center = left = right = leftBlocked = rightBlocked = false;
    if (IsDarkCell(g_party.field.pos.x, g_party.field.pos.y)) {
        return;
    }
    origin.x = x;
    origin.y = y;
    for (along = 0; along >= -4; along--) {
        if (left == 0) {
            if (along > -4 && g_leftSideWalls[-along][0] == 1) {
                cell = OffsetCoordClamped(origin, direction, -1, along);
                code = GetEventCellCode(cell.x, cell.y);
                if (code && (center == 0 || along == 0)) {
                    left = DrawFieldMessage(code, TEXT_BAND_LEFT, 1);
                }
            } else if (leftBlocked == false) {
                if (g_leftFrontWalls[-along][0] == 1) {
                    cell = OffsetCoordClamped(origin, direction, -1, along - 1);
                    code = GetEventCellCode(cell.x, cell.y);
                    if (code) {
                        for (scan = 0; scan > along; scan--) {
                            if (g_centerFrontWalls[-scan]) {
                                left = 2;
                                break;
                            }
                        }
                        if (left == 0) {
                            for (scan = 0; scan >= along; scan--) {
                                if (g_leftSideWalls[-scan][0]) {
                                    left = 2;
                                    break;
                                }
                            }
                            if (left == 0) {
                                left = DrawFieldMessage(code, TEXT_BAND_LEFT, 0);
                            }
                        }
                    }
                } else if (g_leftFrontWalls[-along][0]) {
                    leftBlocked = true;
                }
            }
        }
        if (right == 0) {
            if (along > -4 && g_rightSideWalls[-along][0] == 1) {
                cell = OffsetCoordClamped(origin, direction, 1, along);
                code = GetEventCellCode(cell.x, cell.y);
                if (code && (center == 0 || along == 0)) {
                    right = DrawFieldMessage(code, TEXT_BAND_RIGHT, 1);
                }
            } else if (rightBlocked == false) {
                if (g_rightFrontWalls[-along][0] == 1) {
                    cell = OffsetCoordClamped(origin, direction, 1, along - 1);
                    code = GetEventCellCode(cell.x, cell.y);
                    if (code) {
                        for (scan = 0; scan > along; scan--) {
                            if (g_centerFrontWalls[-scan]) {
                                right = 2;
                                break;
                            }
                        }
                        if (right == 0) {
                            for (scan = 0; scan >= along; scan--) {
                                if (g_rightSideWalls[-scan][0]) {
                                    right = 2;
                                    break;
                                }
                            }
                            if (right == 0) {
                                right = DrawFieldMessage(code, TEXT_BAND_RIGHT, 0);
                            }
                        }
                    }
                } else if (g_rightFrontWalls[-along][0]) {
                    rightBlocked = true;
                }
            }
        }
        if (center == 0) {
            if (g_centerFrontWalls[-along] == 1) {
                cell = OffsetCoordClamped(origin, direction, 0, along - 1);
                code = GetEventCellCode(cell.x, cell.y);
                if (code) {
                    for (scan = 0; scan < along; scan--) {
                        if (g_centerFrontWalls[-scan]) {
                            center = 2;
                            break;
                        }
                    }
                    if (center == 0) {
                        center = DrawFieldMessage(code, TEXT_BAND_CENTER, 0);
                    }
                }
            }
            if (g_centerFrontWalls[-along]) {
                center = 2;
            }
        }
    }
}

b16 DrawFieldMessage(i16 code, i16 band, i16 marked) {
    FieldMessage* message = GetFieldMessage(code);
    char* text = message->text;
    i16 x;
    i16 y;
    if (strlen(text) == 0) {
        return false;
    }
    x = 0;
    y = 0;
    g_scratchBuffer[0] = 0;
    switch (band) {
        case TEXT_BAND_LEFT:
            if (marked) {
                strcpy(g_scratchBuffer, "\201\243");
            }
            strcat(g_scratchBuffer, text);
            x = 16;
            y = 62;
            break;
        case TEXT_BAND_CENTER:
            strcpy(g_scratchBuffer, text);
            x = (40 - strlen(g_scratchBuffer) / 2) * 8;
            y = 40;
            break;
        case TEXT_BAND_RIGHT:
            strcpy(g_scratchBuffer, text);
            if (marked) {
                strcat(g_scratchBuffer, "\201\243");
            }
            x = (78 - strlen(g_scratchBuffer)) * 8;
            y = 62;
            break;
    }
    DrawBandText(
        x,
        y,
        g_scratchBuffer,
        TEXT_ATTR_FLAG1 | TEXT_ATTR(TEXT_COLOR_GREEN, TEXT_COLOR_RED, TEXT_COLOR_BLACK),
        band
    );
    return true;
}

FieldMessage* GetFieldMessage(i16 code) {
    FieldMessageOffsets* messages;
    if (code < 0x40 || code > 0x9f) {
        code = 0x9f;
    }
    messages = HandleReadPtr(s_fieldMessages);
    code -= 0x40;
    return OffsetBy(messages, messages->offsets[code]);
}

void LoadWorldMapBlockImage(i16 block, i16 slot) {
    ImageRequest request;
    i16 variant = block;
    BmpFile* image;
    ClearWorldMapBlock(slot);
    if (block < 0 || block >= 88) {
        return;
    }
    request.file = block + 0x7e00;
    if (block == 76 && !IsEventFlagSet(EVENT_FLAG_BANK_SCENARIO_2, SCENARIO_2_RAINBOW_BRIDGE)) {
        request.file = 0x7e58;
        variant = 88;
    }
    request.variant = 0;
    request.flags = 1;
    image = LoadImageData(&request);
    LoadWorldMapTile(image, slot);
    FreeImageFile(image);
    if (g_worldMapOverlayFlags[variant]) {
        image = LoadImageKind1(&request);
        LoadWorldMapOverlay(image, slot);
        FreeImageFile(image);
    }
    s_worldBlocks[slot].index = block;
}

void LoadWorldMapBlocks(i16 block) {
    if (s_worldBlocks[0].index != block) {
        ClearSceneSurfaces();
        LoadWorldMapBlockImage(block, 0);
        LoadWorldMapBlockImage(block + 1, 1);
        LoadWorldMapBlockImage(block + 2, 2);
        LoadWorldMapBlockImage(block + 8, 3);
        LoadWorldMapBlockImage(block + 9, 4);
        LoadWorldMapBlockImage(block + 10, 5);
    }
}

void ClearWorldMapBlock(i16 slot) {
    s_worldBlocks[slot].reserved = 0;
    s_worldBlocks[slot].index = -1;
}

void ResetWorldMapBlocks(i16 freeOverlay) {
    i16 slot;
    for (slot = 0; slot < 6; slot++) {
        ClearWorldMapBlock(slot);
    }
    if (freeOverlay) {
        s_overlayImage = ResetCachedImageHandle(s_overlayImage);
    }
}

void SwapWorldMapBlocks(i16 first, i16 second) {
    WorldMapBlock saved = s_worldBlocks[first];
    s_worldBlocks[first] = s_worldBlocks[second];
    s_worldBlocks[second] = saved;
}

void DrawWorldMapBlock(i16 slot, i16 x, i16 y) {}

void ScrollWorldMapView(i16 x, i16 y) {
    s_viewX = x;
    s_viewY = y;
    LoadWorldMapBlocks(GetWorldMapBlock(x, y));
    ShowScenePicture();
}

MapCoord GetCenteredWorldMapViewOrigin(i16 x, i16 y) {
    MapCoord origin;
    origin.x = x - 320;
    origin.y = y - 164;
    ClampWorldMapViewOrigin(&origin);
    return origin;
}

MapCoord GetWorldMapViewOrigin(i16 x, i16 y) {
    MapCoord origin;
    origin.x = x - 320;
    if (y % 200 > 100) {
        origin.y = y;
    } else {
        origin.y = y - 164;
    }
    ClampWorldMapViewOrigin(&origin);
    return origin;
}

void RotateWorldMapBlocks(i16 x, i16 y) {
    i32 count;
    if (x > 0) {
        count = x;
        do {
            SwapWorldMapBlocks(0, 1);
            SwapWorldMapBlocks(1, 2);
            SwapWorldMapBlocks(3, 4);
            SwapWorldMapBlocks(4, 5);
        } while (--count);
    } else if (x < 0) {
        count = -x;
        do {
            SwapWorldMapBlocks(2, 1);
            SwapWorldMapBlocks(1, 0);
            SwapWorldMapBlocks(5, 4);
            SwapWorldMapBlocks(4, 3);
        } while (--count);
    }
    if (y > 0) {
        count = y;
        do {
            SwapWorldMapBlocks(0, 3);
            SwapWorldMapBlocks(1, 4);
            SwapWorldMapBlocks(2, 5);
        } while (--count);
    } else if (y < 0) {
        count = -y;
        do {
            SwapWorldMapBlocks(3, 0);
            SwapWorldMapBlocks(4, 1);
            SwapWorldMapBlocks(5, 2);
        } while (--count);
    }
}

MapCoord GetWorldViewBlockDelta(i16 x, i16 y) {
    MapCoord delta = {0, 0};
    i16 current = GetWorldMapBlock(s_viewX, s_viewY);
    i16 next = GetWorldMapBlock(x, y);
    if (current == next) {
        return delta;
    }
    delta.x = next % 8;
    delta.x -= current % 8;
    delta.y = next / 8;
    delta.y -= current / 8;
    return delta;
}

MapCoord GetWorldViewOrigin(void) {
    MapCoord origin;
    origin.x = s_viewX;
    origin.y = s_viewY;
    return origin;
}

#define ResolveWorldMapBlockSlot(block)                                                            \
    do {                                                                                           \
        i16 slot;                                                                                  \
        for (slot = 0; slot < MAP_SCREEN_COUNT; slot++) {                                          \
            if (s_worldBlocks[slot].index == (block)) {                                            \
                (block) = slot;                                                                    \
                break;                                                                             \
            }                                                                                      \
        }                                                                                          \
    } while (0)

u8 GetWorldMapCellCode(i16 layer, i16 x, i16 y) {
    i16 column;
    i16 row;
    i16 block;
    if (!IsWorldCellInMap(x, y)) {
        return WORLD_MAP_CODE_UNRECOGNIZED;
    }
    column = x / WORLD_BLOCK_WIDTH;
    row = y / WORLD_BLOCK_HEIGHT;
    block = column + row * WORLD_BLOCK_COLUMNS;
    ResolveWorldMapBlockSlot(block);
    return ReadWorldMapColorCode(
        x - column * WORLD_BLOCK_WIDTH,
        y - row * WORLD_BLOCK_HEIGHT,
        block,
        layer
    );
}

void FreeWorldMapScreenSave(void) {
    s_savedCursor = FreeHandle(s_savedCursor);
}

void DiscardWorldMapScreenSave(void) {
    FreeWorldMapScreenSave();
}

void RestoreWorldMapCursor(void) {
    RestoreSavedCursor(HandleReadPtr(s_savedCursor));
    FreeWorldMapScreenSave();
}

void RestoreWorldMapScreenSave(void) {
    RestoreWorldMapCursor();
    DiscardWorldMapScreenSave();
}

i16 GetWorldMapMarker(i16* x, i16* y) {
    i16 column;
    i16 row;
    i16 block;
    if (!IsWorldCellInMap(g_worldMapX, g_worldMapY)) {
        return -1;
    }
    column = g_worldMapX / WORLD_BLOCK_WIDTH;
    row = g_worldMapY / WORLD_BLOCK_HEIGHT;
    block = column + row * WORLD_BLOCK_COLUMNS;
    *x = g_worldMapX - column * WORLD_BLOCK_WIDTH - WORLD_MAP_MARKER_ANCHOR;
    *y = g_worldMapY - row * WORLD_BLOCK_HEIGHT - WORLD_MAP_MARKER_ANCHOR;
    ResolveWorldMapBlockSlot(block);
    return block;
}

i16 GetWorldBlock(void) {
    return s_worldBlocks[0].index;
}

u32 AllocLayerImage(void) {
    WordList** cells = AllocCleared(0x28, 1);
    WordList** cell = cells;
    i16 i;
    for (i = 0; i < 7; i++) {
        *cell = AllocCleared(6, 1);
        (*cell)->count = 1;
        (*cell)->words = NULL;
        cell++;
    }
    return (u32)cells;
}

u32 DropLayerImage(u32 image) {
    return 0;
}

i16 GetLayerImageBand(i16 value) {
    i16 band;
    value -= 281;
    for (band = 0; band < 7; ++band) {
        if (value <= 0) {
            return band;
        }
        value -= 225;
    }
    return 6;
}

u32 GetLayerFrame(u32 image, i16 a, i16 z) {
    return 0;
}

void InitWorldPanel(void) {
    s_worldPanel.panel.image = LoadMenuImage(0x118);
    ClearPanelFlags(&s_worldPanel.panel, PANEL_HIDDEN);
}

i16 WorldRowHandler(PanelRow* row, i16 value, i16 op) {
    g_mouseLeftClick = MOUSE_CLICK_NONE;
    ApplyRowCheck(row, value, op);
    return value;
}

void ClearFieldPanelSelection(void) {
    if (g_party.field.moveState == FIELD_MOVE_IDLE) {
        ClearPanelChecks(&s_worldPanel.panel);
    }
}
