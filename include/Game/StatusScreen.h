#ifndef GITEN_GAME_STATUSSCREEN_H
#define GITEN_GAME_STATUSSCREEN_H

#include <rva.h>

#include <EnumDomain.h>
#include <Enums.h>
#include <Game/Character.h>
#include <Game/StateStack.h>
#include <Ints.h>
#include <Ui/MenuBox.h>

extern i16 g_statusMember;
extern b16 g_statusFixedMember;
b16 RunStatusScreen(void);
typedef enum DismissMenuPhase {
    DISMISS_MENU_RESET_SELECTION = 0,
    DISMISS_MENU_WAIT_INPUT = 1,
    DISMISS_MENU_CLOSE = 2
} DismissMenuPhase;

b16 RunDismissMenuState(void);
typedef enum StatusStep {
    STATUS_STEP_DRAW = 0,
    STATUS_STEP_POLL = 1,
    STATUS_STEP_CLOSE = 2,
    STATUS_STEP_ITEMS = 3,
    STATUS_STEP_SKILLS = 4,
    STATUS_STEP_STATS = 5,
    STATUS_STEP_NEXT_MEMBER = 6,
    STATUS_STEP_EXIT = 7,
    STATUS_STEP_EQUIPMENT = 8,
    STATUS_STEP_ATTACH = 9,
    STATUS_STEP_ALIGNMENT = 10
} StatusStep;

enum {
    STATUS_COMMAND_NONE = -1,
    STATUS_COMMAND_CANCEL = -2,
    STATUS_COMMAND_CANCEL_FIXED_MEMBER = -3
};

typedef enum StatusScreenPhase {
    STATUS_PHASE_OPEN = 0,
    STATUS_PHASE_CLOSE = 1,
    STATUS_PHASE_PICK_MEMBER = 2,
    STATUS_PHASE_COMMANDS = 3
} StatusScreenPhase;

enum {
    PICK_MEMBER_STEP_OPEN = 0,
    PICK_MEMBER_STEP_PICKED = 1,
    PICK_MEMBER_STEP_POLL = 2,
    PICK_MEMBER_STEP_CANCELLED = 0xffff
};

i16 RunStatusCommands(void);
i16 GetStatusAnalyzeMode(void);

void ClearStatusMenu(void);
i16 PollStatusMenu(void);
void SetStatusMenuItemFlag(i16 item, i16 flag, i16 on);

i16 DrawStatusLine(i16 x, i16 y, const char* text, i32 attr);
i16 DrawStatusLabel(i16 x, i16 y, const char* text);
void ResetStatusMenu(void);
void CheckStatusMenuItem(i16 item);
void SetStatusMenuItemsHidden(i16 on);

extern char* g_statusStatNames[12];
extern char* g_statusBattleLabels[7];
extern char* g_statusNumberLabels[40];

i16 DrawStatTotals(i16 x, i16 y, CharacterCore* member, CharacterCore* compare);

i16 FormatStatusLine(i16 slot, i16 row);
typedef enum StatusListColumn {
    STATUS_LIST_ALL = 0,
    STATUS_LIST_SUMMONABLE = 1,
    STATUS_LIST_RESERVE_UNFLAGGED = 2,
    STATUS_LIST_UNFLAGGED = 3,
    STATUS_LIST_RESERVE = 4,
    STATUS_LIST_DEMONS = 5
} StatusListColumn;

i16 SetStatusColumn(i16 column);
i16 RunStatusListPicker(i16 close);
i16 PickStatusMember(void);
MenuBox* CreateStatusListMenu(MenuBox* parent);
void StatusListMenuHandler(MenuBox* menu, i16 index, i16 event);
i16 BuildStatusSlots(void);

char* FormatAlignmentLetter(i16 axis, i16 value, char* out);

void SetStatusAnalyzeMode(b16 on);

extern Character* g_rosterPendingMember;
extern i16 g_rosterReturnState;
extern u16 g_rosterReturnPhase;
extern u16 g_rosterReturnStep;

static __inline void SaveRosterReturnState(void) {
    g_rosterReturnState = GetGameState();
    g_rosterReturnPhase = GetGamePhase();
    g_rosterReturnStep = GetGameStep();
}

static __inline void RestoreRosterReturnState(void) {
    SetGameState(g_rosterReturnState);
    SetGamePhase(g_rosterReturnPhase);
    SetGameStep(g_rosterReturnStep);
}

typedef enum RosterReplacementPhase {
    ROSTER_REPLACEMENT_OPEN_LIST = 0,
    ROSTER_REPLACEMENT_PICK_MEMBER = 1,
    ROSTER_REPLACEMENT_APPLY = 2
} RosterReplacementPhase;

b16 ReplaceRosterMember(void);

void EnterStatusScreen(i16 nested);

void LeaveStatusScreen(i16 nested);

void DrawStatusVitals(i16 slot);

void DrawStatusScreen(i16 slot);

i16 OpenStatListWindow(CharacterCore* character);
i16 RunStatPage(i16 command);
i16 RunAlignmentPage(i16 command);
void DrawBattleStatsPanel(i16 x, i16 y, CharacterCore* member, i16 hideIcons);

void DrawStatLine(CharacterCore* character, i16 stat, i16 highlight, i16 window);

#endif
