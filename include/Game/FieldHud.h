#ifndef GITEN_GAME_FIELDHUD_H
#define GITEN_GAME_FIELDHUD_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/GameState.h>
#include <Game/ViewDirection.h>
#include <Ints.h>
#include <Ui/Panel.h>

typedef enum FieldPanelRowIndex {
    FIELD_PANEL_ROW_REORDER = 0,
    FIELD_PANEL_ROW_STATUS = 1,
    FIELD_PANEL_ROW_SKILL = 2,
    FIELD_PANEL_ROW_ITEM = 3,
    FIELD_PANEL_ROW_DDS = 4,
    FIELD_PANEL_ROW_FIGHT = 5,
    FIELD_PANEL_ROW_TALK = 6,
    FIELD_PANEL_ROW_MAPPING = 7,
    FIELD_PANEL_ROW_MENU = 8,
    FIELD_PANEL_ROW_COUNT = 9
} FieldPanelRowIndex;

b16 CanOpenAutomap(void);

void RevealAutomapCells(i16 x, i16 y);

MapCoord GetAreaSize(i16 level);

i16 GetWorldBlock(void);

MapCoord GetWorldViewOrigin(void);

i16 CommandRowHandler(PanelRow* row, i16 value, i16 op);
i16 ReorderRowHandler(PanelRow* row, i16 value, i16 op);
i16 StatusRowHandler(PanelRow* row, i16 value, i16 op);
i16 SkillRowHandler(PanelRow* row, i16 value, i16 op);
i16 ItemRowHandler(PanelRow* row, i16 value, i16 op);
b16 CanHumanMemberAct(void);
i16 DdsRowHandler(PanelRow* row, i16 value, i16 op);
i16 FightRowHandler(PanelRow* row, i16 value, i16 op);
i16 TalkRowHandler(PanelRow* row, i16 value, i16 op);
i16 MappingRowHandler(PanelRow* row, i16 value, i16 op);
i16 MenuRowHandler(PanelRow* row, i16 value, i16 op);
void SetFieldPanelImage(u32 image);
b32 RunFieldPanelRowAndChangeFlags(i16 row, i32 checkCommand, u16 clearMask, u16 setMask);
b32 ExchangeFieldPanelRowChecked(i16 row, i16 checked);
b32 IsFieldPanelRowChecked(i16 row);
void TalkCommand(void);
void FightCommand(i16 id);
void GunCommand(i16 id);
void SkillCommand(i16 id);
void ItemCommand(i16 id);
b16 CanMemberAct(i16 id);
void DefenceCommand(i16 id);
void ReturnCommand(i16 id);
void DdsCommand(void);
void StatusCommand(void);
i16 WorldRowHandler(PanelRow* row, i16 value, i16 op);

u32 LoadMenuImage(i16 id);

MapCoord GetPanelSize(Panel* panel);

void RedrawFieldAt(i16 x, i16 y, i16 direction);

i16 RequestTalk(void);

void RefreshStatusPanel(i16 force);

extern i16 g_viewX;
extern i16 g_viewY;
extern i16 g_viewReset;

b16 PrepareFieldRedraw(i16 force);

void ResetWorldCursorCell(void);
void FreeFieldImage(void);
b16 RebuildFieldView(void);

void InitWorldPanel(void);

#endif
