#ifndef GITEN_GAME_FIELDHUD_H
#define GITEN_GAME_FIELDHUD_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/GameState.h>
#include <Game/ViewDirection.h>
#include <Ints.h>
#include <Ui/Panel.h>

GZ_ENUM_BEGIN_SPLIT(FieldPanelRowIndex, i16)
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
GZ_ENUM_END_SPLIT(FieldPanelRowIndex)

// Callees of the field-screen unit (Game/fieldscreen.c), label-only until
// their TUs are claimed. Kept out of the headers field.c and fieldmain.c
// include (TU state).

// @identity-TODO: whether a member who can act (the leader, member 10 or 11)
// is present on a cell that allows it; the talk, DDS and mapping commands
// and the automap check it.
b16 CanOpenAutomap(void);

// Reveals connected cells around x/y in the current automap block.
void RevealAutomapCells(i16 x, i16 y);

// The origin (+0x34/+0x36) of level `level`'s area-map block.
MapCoord GetAreaSize(i16 level);

// The world-map block the view shows (-1: none).
i16 GetWorldBlock(void);

// The world-map view's top-left world cell.
MapCoord GetWorldViewOrigin(void);

// The row handlers of the field command panel (fieldscreen.c) and the world
// panel (worldblocks.c).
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
b32 RunFieldPanelRowAndChangeFlags(
    GZ_ENUM_PARAM(FieldPanelRowIndex, i16) row,
    i32 checkCommand,
    GZ_ENUM_PARAM(PanelFlags, u16) clearMask,
    GZ_ENUM_PARAM(PanelFlags, u16) setMask
);
b32 ExchangeFieldPanelRowChecked(GZ_ENUM_PARAM(FieldPanelRowIndex, i16) row, i16 checked);
b32 IsFieldPanelRowChecked(GZ_ENUM_PARAM(FieldPanelRowIndex, i16) row);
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

// The Windows port reports no saved screen area for a panel.
MapCoord GetPanelSize(Panel* panel);

void RedrawFieldAt(i16 x, i16 y, GZ_ENUM_PARAM(ViewDirection, i16) direction);

i16 RequestTalk(void);

// The status panel redraw (`force` redraws even without a pending request).
// @identity-TODO: the map position and word the held view keeps; the word
// is cleared with them and read nowhere else.
void RefreshStatusPanel(i16 force);

extern i16 g_viewX;
extern i16 g_viewY;
extern i16 g_viewReset;

b16 PrepareFieldRedraw(i16 force);

void ResetWorldCursorCell(void);
void FreeFieldImage(void);
b16 RebuildFieldView(void);

void InitWorldPanel(void);

#endif // GITEN_GAME_FIELDHUD_H
