#include <rva.h>

#include <File/DataFile.h>
#include <Game/BagItems.h>
#include <Game/FieldHud.h>
#include <Game/ItemMenu.h>
#include <Game/Scene.h>
#include <Gfx/ScreenLayer.h>
#include <Gfx/ScreenSave.h>
#include <Gfx/VramAccess.h>
#include <Mem/Alloc.h>
#include <Mem/Handle.h>
#include <Script/LongVar.h>
#include <Script/Script.h>
#include <Script/ScriptOps.h>
#include <Script/ScriptPanel.h>
#include <Script/ScriptText.h>
#include <Script/ScriptVars.h>
#include <Script/TextState.h>
#include <Text/TextPlane.h>
#include <Text/TextWindow.h>
#include <Ui/MenuBox.h>
#include <Ui/Message.h>
#include <Ui/Panel.h>
#include <Util/List.h>
#include <Util/Scratch.h>
#include <Util/Text.h>

#include <stddef.h>
#include <stdio.h>
#include <string.h>

char g_scratchBuffer[0x200];

char g_textLine[0x100] = {0};

static ScriptPanel* s_scriptPanels = NULL;

char g_capturedText[0x100] = {0};

static ScriptWindowNode* s_windowStack = NULL;

i16 g_textCaptureOn = 0;

void ErasePanelPictures(Panel* panel) {
    i16 i;
    for (i = 0; i < GetPanelRowCount(panel); i++) {
        ErasePictureSurface(GetPanelRowId(GetPanelRow(panel, i)));
    }
}

void DestroyScriptPanel(ScriptPanel* node) {
    RestoreSavedCursor(HandleReadPtr(node->screenSave));
    FreeHandle(node->screenSave);
    FreeBlock(node->jumps);
    node->flags.drawn = false;
    ErasePanelPictures(node->panel);
    ReleasePanel(node->panel, true);
    FreeBlock(node);
}

void CloseLastScriptPanel(void) {
    ScriptPanel* node = ListLast(s_scriptPanels);
    if (node) {
        ListUnlink(node);
        DestroyScriptPanel(node);
    }
}

void FreeScriptPanels(void) {
    while (s_scriptPanels) {
        CloseLastScriptPanel();
    }
}

void ResetScriptPanels(void) {
    FreeScriptPanels();
}

void CloseScriptInterface(void) {
    FreeScriptPanels();
    CloseItemMenu();
}

ScriptPanel* CreateScriptPanel(i16 image, i16 count, i16 x, i16 y) {
    ScriptPanel* node = AllocCleared(1, sizeof(ScriptPanel));
    i16 i;
    MapCoord size;
    node->next = NULL;
    node->prev = NULL;
    node->panel = CreateImagePanel(NULL, image, count, 0);
    SetPanelPosition(node->panel, x, y);
    node->jumps = AllocCleared(count, sizeof(ScriptPanelJump));
    for (i = 0; i < count; i++) {
        GetScriptPanelJump(node, i)->value = SCRIPT_PANEL_NO_JUMP;
    }
    node->image = image;
    ListAppend(&s_scriptPanels, node);
    size = GetPanelSize(node->panel);
    node->screenSave = AllocScreenSaveHandle(size.x, size.y);
    node->flags.drawn = false;
    return node;
}

void DrawScriptPanel(ScriptPanel* node) {
    i16* cell;
    i16 token;
    if (!node->flags.drawn) {
        cell = HandleWritePtr(node->screenSave);
    } else {
        cell = NULL;
    }
    token = SaveDrawState();
    ClearPanel(node->panel, cell);
    RestoreDrawState(token);
    node->flags.drawn = true;
}

b16 CloseScriptPanelByImage(i16 image) {
    ScriptPanel* node;
    for (node = s_scriptPanels; node; node = node->next) {
        if (node->image == image) {
            ListUnlink(node);
            DestroyScriptPanel(node);
            return true;
        }
    }
    return false;
}

void OpOpenScriptPanel(void) {
    i16 image = ReadScriptValue();
    i16 count = ReadScriptValue();
    i16 x = ReadScriptValue();
    i16 y = ReadScriptValue();
    if (image == 0x113) {
        ClearPool();
    }
    CreateScriptPanel(image, count, x, y);
}

void OpCloseScriptPanel(void) {
    CloseScriptPanelByImage(ReadScriptValue());
}

void CloseAllScriptPanels(void) {
    FreeScriptPanels();
}

void OpSetPanelEntryJump(void) {
    ScriptPanel* node = ListLast(s_scriptPanels);
    i16 index = ReadScriptValue();
    u16 jump = ReadScriptWord();
    if (GetPanelRowCount(node->panel) > index) {
        GetScriptPanelJump(node, index)->value = jump;
    }
}

void DrawScriptPanels(void) {
    ScriptPanel* node;
    for (node = s_scriptPanels; node; node = node->next) {
        DrawScriptPanel(node);
    }
}

void OpSkipPanelOperands(void) {
    ListLast(s_scriptPanels);
    ReadScriptValue();
    ReadScriptValue();
}

void SetLastPanelRowState(i16 index, u16 flags) {
    ScriptPanel* node = ListLast(s_scriptPanels);
    Panel* panel = node->panel;
    if (GetPanelRowCount(panel) > index) {
        AssignPanelRowState(panel, index, flags);
    }
}

void OpSetPanelEntryValue(void) {
    i16 index = ReadScriptValue();
    u16 flags = ReadScriptValue();
    SetLastPanelRowState(index, flags);
}

i16 PollScriptPanels(void) {
    const ScriptPanel* node;
    const ScriptPanel* last;
    i16 count;
    PollScriptItemMenu();
    count = 0;
    last = NULL;
    for (node = s_scriptPanels; node; node = node->next) {
        last = node;
        count++;
    }
    if (last == NULL) {
        return PANEL_INPUT_NONE;
    }
    count++;
    node = last;
    while (count > 1) {
        i16 row;
        count--;
        row = PollPanel(node->panel);
        if (row == PANEL_INPUT_NONE) {
            node = node->prev;
        } else {
            const ScriptPanelJump jump = *GetScriptPanelJump(node, row);
            if (jump.value != SCRIPT_PANEL_NO_JUMP) {
                CallScript(jump.parts.file, jump.parts.entry);
                SetScriptLongVar(0x19, row);
                SetScriptLongVar(0x18, IsPanelRowChecked(node->panel, row));
                SetScriptLongVar(0x17, !WasPanelRightClicked(node->panel));
                SetScriptLongVar(0x16, count);
            }
            return row;
        }
    }
    return PANEL_INPUT_NONE;
}

b16 DrawScriptPanelByImage(i16 image) {
    ScriptPanel* node;
    for (node = s_scriptPanels; node; node = node->next) {
        if (node->image == image) {
            DrawScriptPanel(node);
            return true;
        }
    }
    return false;
}

void OpSetLastPanelFlag(void) {
    ScriptPanel* node = ListLast(s_scriptPanels);
    if (!ReadScriptValue()) {
        ClearPanelFlags(node->panel, PANEL_INPUT_DISABLED);
    } else {
        SetPanelFlags(node->panel, PANEL_INPUT_DISABLED);
    }
}

void OpCreateScriptMenu(void) {
    i16 variable = ReadLongVarIndex();
    i16 window = ReadScriptValue();
    i16 pageRows = ReadScriptValue();
    u32 tag = ReadScriptValue();
    i16 itemCount = ReadScriptValue();
    i16 file;
    i16 entry;
    i16 panelRows;
    i16 x;
    i16 y;
    i16 cancelEnabled;
    i16 highlight;
    MenuBox* menu;
    ReadScriptBytePair(&file, &entry);
    panelRows = ReadScriptValue();
    x = ReadScriptValue();
    y = ReadScriptValue();
    cancelEnabled = ReadScriptValue();
    highlight = ReadScriptValue();
    menu = CreateMenuBox(NULL, window, panelRows);
    MoveMenuBox(menu, x, y);
    SetMenuItems(menu, pageRows, (void*)tag, itemCount, RunScriptMenuHandler);
    SetTextPlaneCancelEnabled(menu->plane, cancelEnabled);
    if (!cancelEnabled) {
        SetPanelFlags(menu->list, PANEL_ALLOW_RIGHT_CLICK | PANEL_IGNORE_RIGHT_CLICK);
    } else {
        ClearPanelFlags(menu->list, PANEL_ALLOW_RIGHT_CLICK);
    }
    SetTextPlaneHighlightMode(menu->plane, highlight);
    menu->context.script.file = file;
    menu->context.script.entry = entry;
    SetScriptLongVar(variable, (u32)menu);
}

void RunScriptMenuHandler(MenuBox* menu, i16 index, i16 event) {
    CallScript(menu->context.script.file, menu->context.script.entry);
    SetScriptLongVar(0x12, (u32)menu);
    SetScriptLongVar(0x13, event + 1);
    SetScriptLongVar(0x14, index);
    SetScriptLongVar(0x15, menu->cursor);
    SetScriptLongVar(0x16, index - menu->cursor);
    RunCurrentScript();
}

void OpRunScriptMenu(void) {
    MenuBox* menu = (MenuBox*)ReadScriptValue();
    i16 index = ReadLongVarIndex();
    SetScriptLongVar(index, RunMenu(menu));
}

void OpDestroyScriptMenu(void) {
    i16 index = ReadLongVarIndex();
    SetScriptLongVar(index, (u32)DestroyMenuBox((MenuBox*)GetScriptLongVar(index)));
}

void OpAddMenuLine(void) {
    MenuBox* menu = (MenuBox*)ReadScriptValue();
    i16 attr = ReadScriptValue();
    i16 value = ReadScriptValue();
    i16 flags = ReadScriptValue();
    AddMenuLine(menu->plane, g_textLine, attr, value, flags);
}

void OpGetMenuTag(void) {
    MenuBox* menu = (MenuBox*)ReadScriptValue();
    i16 index = ReadLongVarIndex();
    SetScriptLongVar(index, menu->items.tag);
}

void OpSetMenuLineColor(void) {
    MenuBox* menu = (MenuBox*)ReadScriptValue();
    i16 line = ReadScriptValue();
    u16 attr;
    TextPoint pos;
    attr = ReadScriptValue();
    SetMenuLineAttr(menu->plane, line, attr);
    pos = GetMenuLinePos(menu->plane, line);
    PaintTextRun(menu->plane, pos.x, pos.y, attr);
}

void OpClearMenuHighlight(void) {
    ClearTextPlaneHighlight(((MenuBox*)ReadScriptValue())->plane);
}

void OpGetMenuCursor(void) {
    MenuBox* menu = (MenuBox*)ReadScriptValue();
    i16 index = ReadLongVarIndex();
    SetScriptLongVar(index, menu->cursor);
}

void OpRedrawScriptMenu(void) {
    MenuBox* menu = (MenuBox*)ReadScriptValue();
    menu->flags |= 1;
}

void OpSetMenuScroll(void) {
    MenuBox* menu = (MenuBox*)ReadScriptValue();
    i16 pos = ReadScriptValue();
    i16 step = ReadScriptValue();
    if (step != -1) {
        ResetTextPlaneLineStep(menu->plane, step);
    }
    if (pos != -1) {
        SetTextPlaneFirstSelectableRow(menu->plane, pos, true);
    }
}

void SetTextCapture(i16 on) {
    g_textCaptureOn = on;
}

b16 CaptureTextChar(u16 ch) {
    if (!g_textCaptureOn) {
        return false;
    }
    AppendTextChar(g_capturedText, ch);
    return true;
}

void ClearTextBuffers(void) {
    memset(g_capturedText, 0, sizeof(g_capturedText));
    memset(g_textLine, 0, sizeof(g_textLine));
}

void ClearCapturedText(void) {
    memset(g_capturedText, 0, sizeof(g_capturedText));
}

static __inline void WriteFormattedTextLine(i16 column) {
    i16 i;
    for (i = 0; i < column; i++) {
        if (g_textLine[i] == 0) {
            g_textLine[i] = ' ';
        }
    }
    for (i = 0; g_scratchBuffer[i]; i++) {
        g_textLine[column + i] = g_scratchBuffer[i];
    }
}

void OpFormatNumber(void) {
    i16 column = ReadScriptValue();
    i16 width = ReadScriptValue();
    i16 digits = ReadScriptValue();
    i16 left = ReadScriptValue();
    i32 value = ReadScriptValue();
    if (left) {
        sprintf(g_scratchBuffer, "%-*.*ld", width, digits, value);
    } else {
        sprintf(g_scratchBuffer, "%*.*ld", width, digits, value);
    }
    WriteFormattedTextLine(column);
}

void OpFormatCapturedText(void) {
    i16 column = ReadScriptValue();
    i16 width = ReadScriptValue();
    i16 length = ReadScriptValue();
    i16 left = ReadScriptValue();
    if (left) {
        sprintf(g_scratchBuffer, "%-*.*s", width, length, g_capturedText);
    } else {
        sprintf(g_scratchBuffer, "%*.*s", width, length, g_capturedText);
    }
    WriteFormattedTextLine(column);
}

void SetCapturedText(const char* text) {
    strcpy(g_capturedText, text);
}

void OpAllocLongArray(void) {
    i16 index = ReadLongVarIndex();
    i16 count = ReadScriptValue();
    SetScriptLongVar(index, CreateArrayHandle(count, sizeof(u32)));
}

void OpFreeLongArray(void) {
    i16 index = ReadLongVarIndex();
    SetScriptLongVar(index, FreeHandle(GetScriptLongVar(index)));
}

#define ReadLongArray(index) ((u32*)HandleReadPtr(GetScriptLongVar(index)))
#define WriteLongArray(index) ((u32*)HandleWritePtr(GetScriptLongVar(index)))

void OpGetLongArrayItem(void) {
    i16 array = ReadLongVarIndex();
    i16 item = ReadScriptValue();
    i16 index = ReadLongVarIndex();
    SetScriptLongVar(index, ReadLongArray(array)[item]);
}

void OpSetLongArrayItem(void) {
    i16 array = ReadLongVarIndex();
    i16 item = ReadScriptValue();
    u32 value = ReadScriptValue();
    WriteLongArray(array)[item] = value;
}

void OpLoadDataFile(void) {
    i16 index = ReadLongVarIndex();
    i16 kind = ReadScriptValue();
    i16 id = ReadScriptValue();
    i16 skip = ReadScriptValue();
    i16 encrypted = ReadScriptValue();
    FILE* fp = OpenDataFile(id, kind, 0);
    i32 handle;
    while (skip) {
        SkipRawBlock(fp);
    }
    if (!encrypted) {
        handle = ReadRawHandle(fp);
    } else {
        handle = ReadCryptHandle(fp);
    }
    CloseDataFile(fp);
    SetScriptLongVar(index, handle);
}

void OpFreeDataFile(void) {
    i16 index = ReadLongVarIndex();
    SetScriptLongVar(index, FreeHandle(GetScriptLongVar(index)));
}

static __inline i32 ReadSizedDataInt(const u8* data, i16 offset, i16 size, i16 sign) {
    i32 value;
    value = 0;
    while (size) {
        size--;
        value = (value << 8) + data[offset + size];
        if (sign < 0) {
            sign = 1;
            if (data[offset + size] >= 0x80) {
                value -= 0x100;
            }
        }
    }
    return value;
}

#define GetRecordDataOffset(data, record) (((i16*)(data))[record])
void OpReadRecordInt(void) {
    i16 array = ReadLongVarIndex();
    i16 record = ReadScriptValue();
    i16 offset = ReadScriptValue();
    i16 size = ReadScriptValue();
    i16 index = ReadLongVarIndex();
    i16 sign = 1;
    u8* data;
    i32 value;
    if (size < 0) {
        sign = -1;
        size = -size;
    }
    data = HandleReadPtr(GetScriptLongVar(array));
    offset += GetRecordDataOffset(data, record);
    value = ReadSizedDataInt(data, offset, size, sign);
    SetScriptLongVar(index, value);
}

void OpReadDataInt(void) {
    i16 array = ReadLongVarIndex();
    i16 offset = ReadScriptValue();
    i16 size = ReadScriptValue();
    i16 index = ReadLongVarIndex();
    i16 sign = 1;
    u8* data;
    i32 value;
    if (size < 0) {
        sign = -1;
        size = -size;
    }
    data = HandleReadPtr(GetScriptLongVar(array));
    value = ReadSizedDataInt(data, offset, size, sign);
    SetScriptLongVar(index, value);
}

void OpSaveSceneCell(void) {
    i16 index = ReadLongVarIndex();
    i32 handle = CreateArrayHandle(SCENE_CELL_BYTE_COUNT, sizeof(u8));
    GetSceneCell(HandleWritePtr(handle));
    SetScriptLongVar(index, handle);
}

void OpCaptureDataString(void) {
    i16 array = ReadLongVarIndex();
    i16 offset = ReadScriptValue();
    SetCapturedText((char*)HandleReadPtr(GetScriptLongVar(array)) + offset);
}

void OpCaptureRecordString(void) {
    i16 array = ReadLongVarIndex();
    i16 record = ReadScriptValue();
    i16 offset = ReadScriptValue();
    char* data = HandleReadPtr(GetScriptLongVar(array));
    SetCapturedText(data + (i16)(GetRecordDataOffset(data, record) + offset));
}

void OpCallTextScript(void) {
    i16 source = ReadScriptValue();
    if (source == 0) {
        CallTextScript(g_textLine);
        return;
    }
    CallTextScript(g_capturedText);
}

i16 StackScriptWindow(i16 window) {
    ScriptWindowNode* node = AllocCleared(1, sizeof(ScriptWindowNode));
    node->window = window;
    ListAppend(&s_windowStack, node);
    return window;
}

i16 OpenScriptWindow(u16 kind, i16 arg) {
    i16 window = CreateTextPlane(kind, arg);
    SetTextWindowScrollTop(window, 2);
    SetTextScrollMode(true);
    return StackScriptWindow(window);
}

void CloseScriptWindows(void) {
    ScriptWindowNode* node;
    while (s_windowStack) {
        node = ListPopLast(s_windowStack);
        if (node) {
            if (node->window >= 0) {
                CloseTextWindow(node->window);
            }
            FreeBlock(node);
        }
    }
}

i16 TopScriptWindow(void) {
    ScriptWindowNode* node = ListLast(s_windowStack);
    if (!node) {
        return TEXT_PLANE_NONE;
    }
    return node->window;
}

void OpStackMessageWindow(void) {
    ScriptWindowNode* node;
    i16 op = ReadScriptValue();
    switch (op) {
        case SCRIPT_WINDOW_STACK_PUSH_MESSAGE:
            StackScriptWindow(OpenMessageWindow());
            break;
        case SCRIPT_WINDOW_STACK_DROP_TOP:
            node = ListPopLast(s_windowStack);
            if (node) {
                FreeBlock(node);
            }
            break;
    }
}

void OpPushScriptWindow(void) {
    i16 window;
    i16 kind = ReadScriptValue();
    if (kind == 5) {
        kind = 0xe;
    }
    window = OpenScriptWindow(kind, 0);
    RepaintTextPlane(window, 1);
}

void PopScriptWindow(void) {
    ScriptWindowNode* node = ListPopLast(s_windowStack);
    if (node) {
        if (node->window >= 0) {
            CloseTextWindow(node->window);
        }
        FreeBlock(node);
    }
}

b16 OpStepListMenu(void) {
    i16 mode = ReadScriptValue();
    i16 stepVar = ReadLongVarIndex();
    i16 step = GetScriptLongVar(stepVar);
    i16 resultVar = ReadLongVarIndex();
    i16 result = 0;
    switch (mode) {
        case SCRIPT_ITEM_LIST_BUY:
            result = StepItemBuyMenu(&step);
            break;
        case SCRIPT_ITEM_LIST_SELL:
            result = StepItemSellMenu(&step);
            break;
    }
    SetScriptLongVar(stepVar, step);
    SetScriptLongVar(resultVar, result);
    return false;
}

void OpSetMenuCharacter(void) {
    SetItemMenuCharacter(ReadScriptValue());
}
