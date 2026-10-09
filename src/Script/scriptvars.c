// @identity-TODO: the original TU name is unproven. Sprite commands and
// script variables share ordinary data and BSS contributions.

#include <rva.h>

#include <EnumDomain.h>
#include <File/DataFile.h>
#include <File/DataFileKind.h>
#include <Game/CharInfo.h>
#include <Game/Condition.h>
#include <Game/FieldMain.h>
#include <Game/FieldObject.h>
#include <Game/FieldScreen.h>
#include <Game/FieldSight.h>
#include <Game/FieldSupport.h>
#include <Game/FieldView.h>
#include <Game/GameState.h>
#include <Game/InfoBar.h>
#include <Game/LevelUp.h>
#include <Game/MapArea.h>
#include <Game/Scene.h>
#include <Game/ScreenEffect.h>
#include <Game/StateStack.h>
#include <Game/WaitLoop.h>
#include <Game/WaitState.h>
#include <Gfx/Background.h>
#include <Gfx/Blit.h>
#include <Gfx/Motion.h>
#include <Gfx/Render.h>
#include <Gfx/Scene.h>
#include <Gfx/ScreenMode.h>
#include <Gfx/ScreenSave.h>
#include <Gfx/Sprite.h>
#include <Gfx/VideoState.h>
#include <Gfx/Vram.h>
#include <Gfx/VramAccess.h>
#include <Gfx/VramCell.h>
#include <Input/Mouse.h>
#include <Mem/Alloc.h>
#include <Mem/Handle.h>
#include <Platform/PlatformApi.h>
#include <Script/EventFlags.h>
#include <Script/LongVar.h>
#include <Script/ObjectRef.h>
#include <Script/Script.h>
#include <Script/ScriptBlock.h>
#include <Script/ScriptCmd.h>
#include <Script/ScriptOperand.h>
#include <Script/ScriptOps.h>
#include <Script/ScriptPanel.h>
#include <Script/ScriptSprite.h>
#include <Script/ScriptState.h>
#include <Script/ScriptStatus.h>
#include <Script/ScriptText.h>
#include <Script/ScriptVars.h>
#include <Script/TextState.h>
#include <Script/TextToken.h>
#include <Text/TextPlane.h>
#include <Text/TextPlaneAttr.h>
#include <Text/TextWindow.h>
#include <Ui/Message.h>
#include <Util/Debug.h>
#include <Util/Range.h>
#include <Util/Scratch.h>

#include <mbstring.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

GZ_ENUM_CONST_BEGIN(ScriptFadeTiming)
    SCRIPT_FADE_MIN_FRAMES_PER_ALPHA_STEP = 1,
    SCRIPT_FADE_CLEAR_FRAMES_PER_ALPHA_STEP = 1
GZ_ENUM_CONST_END(ScriptFadeTiming)

#define SCRIPT_MESSAGE_HOOK_NONE (-1)
#define SCRIPT_MESSAGE_HOOK_DISABLE_BYTE 0xff

DATA(0x00069828)
static i16 s_messageHookFile = SCRIPT_MESSAGE_HOOK_NONE;

DATA(0x0006982c)
static i16 s_messageHookEntry = SCRIPT_MESSAGE_HOOK_NONE;

DATA(0x000815a0)
char g_formattedNumber[64] = {0};

// The script's 32-bit variables (script operands address them 0..25).
DATA(0x000815e0)
u32 g_scriptLongVars[SCRIPT_LONG_VAR_COUNT] = {0};

DATA(0x00081648)
static ScriptScratchValue s_scratchValue = {0};

// Operand widths for reading or writing the script scratch value. Width 3
// uses the same full 32-bit transfer as width 4.
GZ_ENUM_BEGIN_SPLIT(ScriptScratchWidth, i16)
    SCRIPT_SCRATCH_BYTE = 1,
    SCRIPT_SCRATCH_WORD = 2,
    SCRIPT_SCRATCH_FULL_AT_THREE = 3,
    SCRIPT_SCRATCH_FULL = 4
GZ_ENUM_END_SPLIT(ScriptScratchWidth)

// Negative operation operands select a transfer; nonnegative operands are
// script register indices copied directly to the destination long variable.
GZ_ENUM_CONST_BEGIN(ScriptScratchTransfer)
    SCRIPT_SCRATCH_PEEK = -1,
    SCRIPT_SCRATCH_POKE = -2
GZ_ENUM_CONST_END(ScriptScratchTransfer)

// @identity-TODO: a counter that advances once per call of its tick while
// counting is on; a script opcode reads it into a variable.
DATA(0x0008164c)
u32 g_tickCounter = 0;

// The tick counter's states.
GZ_ENUM_BEGIN_SPLIT(TickCounterState, i16)
    TICK_COUNT_PAUSED = -1,
    TICK_COUNT_STOPPED = 0,
    TICK_COUNT_RUNNING = 1
GZ_ENUM_END_SPLIT(TickCounterState)

DATA(0x00081650)
static GZ_ENUM_STORAGE(TickCounterState, i16) s_tickCountOn = TICK_COUNT_STOPPED;

// @identity-TODO: the option word the script's window-opening opcode passes on.
// Set while a script builds a choice list; the text writer takes it with
// every character.
DATA(0x00081654)
b16 g_inChoices = false;

DATA(0x00081658)
static i16 s_pendingScene = 0;

DATA(0x0008165c)
static i16 s_pendingSceneEntry = 0;

DATA(0x00081660)
static ScriptChoice* s_choices = NULL;

DATA(0x00081664)
static i16 s_choiceIndex = 0;

DATA(0x00081668)
static i16 s_choiceColumns = 0;

DATA(0x0008166c)
static i16 s_choiceColumnWidth = 0;

DATA(0x00081670)
static i16 s_choiceTop = 0;

DATA(0x00081674)
static i16 s_choiceX = 0;

DATA(0x00081678)
static i16 s_choiceY = 0;

DATA(0x0008167c)
static i16 s_choiceDisabled = 0;

DATA(0x00081680)
GZ_ENUM_STORAGE(MouseCancelMode, i16) g_windowOption = MOUSE_CANCEL_DISCARD;

// Whether the field objects were frozen when a script thawed them.
DATA(0x00081684)
static i16 s_objectsWereFrozen = 0;

// The loaded script files, oldest first.
DATA(0x00081688)
ScriptFileEntry* g_scriptFiles = NULL;

// @identity-TODO: a script-set countdown that other code draws down; the
// script fires its pending event once it reaches zero.
DATA(0x0008168c)
u32 g_countdown = 0;

// @identity-TODO: when set, the script's message opcode waits in a loop until
// the wait is released.
// The script file and entry the countdown fires.
DATA(0x00081690)
static i16 s_countdownFile = 0;

DATA(0x00081694)
static i16 s_countdownEntry = 0;

DATA(0x00081698)
static b16 s_holdOn = false;

// The handle of the block that holds generated script text.
DATA(0x0008169c)
static i32 s_textScript = 0;

// A one-use placement override selected by a shopkeeper image and location.
DATA(0x000816a0)
GZ_ENUM_STORAGE(SpritePlacementOverride, i8) g_shopKind = SPRITE_OVERRIDE_NONE;

// Loads an image into a sprite slot: operands slot, image and a load argument.
// The traces are the developer's checks that a shopkeeper image is only loaded
// at its own shop.
RVA(0x000397b0, 0xaa0)
b16 OpLoadSprite(void) {
    i16 slot = ReadScriptValue();
    i16 image = ReadScriptValue();
    i16 arg = ReadScriptValue();

    if (image == 0xe && g_party.field.pos.area == MAP_AREA_RESISTANCE_FRONTLINE_BASE
        && g_party.field.pos.level == 3 && g_party.field.pos.x == 4 && g_party.field.pos.y == 2) {
        g_shopKind = SPRITE_OVERRIDE_IMAGE_SLOT_ONE;
        slot = 1;
    } else if (slot == 2 && image == 2 && g_party.field.pos.area == MAP_AREA_HATSUDAI
               && g_party.field.pos.level == 8 && g_party.field.pos.x == 2
               && g_party.field.pos.y == 1) {
        g_shopKind = SPRITE_OVERRIDE_IMAGE_SLOT_ZERO;
        slot = 0;
    } else if (slot == 1 && image == 0x18) {
        g_shopKind = SPRITE_OVERRIDE_RAISE_MATCHING;
    } else if (image == 0x25) {
        if (g_party.field.pos.area == MAP_AREA_HATSUDAI && g_party.field.pos.level == 6
            && g_party.field.pos.x == 7 && g_party.field.pos.y == 6) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y213;
            // 初台の道具屋でない場合は連絡して下さい。Takubo
            DebugTrace(
                "\n\217\211\221\344\202\314\223\271\213\357\211\256\202\305\202\310\202\242\217\352"
                "\215\207\202\315\230A\227\215\202\265\202\304\211\272\202\263\202\242\201BTakubo\n"
            );
        }
    } else if (image == 0x29) {
        if (g_party.field.pos.area == MAP_AREA_HATSUDAI && g_party.field.pos.level == 6
            && g_party.field.pos.x == 8 && g_party.field.pos.y == 2) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y212;
            // 初台Ｂ６Ｆの食料庫でない場合は連絡して下さい。Takubo
            DebugTrace(
                "\n\217\211\221\344\202a\202U\202e\202\314\220H\227\277\214\311\202\305\202\310\202"
                "\242\217\352\215\207\202\315\230A\227\215\202\265\202\304\211\272\202\263\202\242"
                "\201BTakubo\n"
            );
        }
    } else if (image == 0x2b) {
        if (g_party.field.pos.area == MAP_AREA_RINKAI_COLISEUM && g_party.field.pos.level == 1
            && g_party.field.pos.x == 0xb && g_party.field.pos.y == 9) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y212;
            // 臨海コロシアムの薬屋でない場合は連絡して下さい。Takubo
            DebugTrace(
                "\n\227\325\212C\203R\203\215\203V\203A\203\200\202\314\226\362\211\256\202\305\202"
                "\310\202\242\217\352\215\207\202\315\230A\227\215\202\265\202\304\211\272\202\263"
                "\202\242\201BTakubo\n"
            );
        } else if ((g_party.field.pos.area == MAP_AREA_HATSUDAI && g_party.field.pos.level == 8
                    && g_party.field.pos.x == 7 && g_party.field.pos.y == 7)
                   || (g_party.field.pos.area == MAP_AREA_MY_CITY && g_party.field.pos.level == 0
                       && g_party.field.pos.x == 5 && g_party.field.pos.y == 9)
                   || (g_party.field.pos.area == MAP_AREA_SHANSHAN_CITY
                       && g_party.field.pos.level == 0 && g_party.field.pos.x == 0xa
                       && g_party.field.pos.y == 3)
                   || (g_party.field.pos.area == MAP_AREA_OCHANOMIZU && g_party.field.pos.level == 6
                       && g_party.field.pos.x == 1 && g_party.field.pos.y == 5)
                   || (g_party.field.pos.area == MAP_AREA_AKIHABARA_STATION_BUILDING
                       && g_party.field.pos.level == 2 && g_party.field.pos.x == 8
                       && g_party.field.pos.y == 1)
                   || (g_party.field.pos.area == MAP_AREA_MILLENNIUM_HOSPITAL
                       && g_party.field.pos.level == 1 && g_party.field.pos.x == 6
                       && g_party.field.pos.y == 2)
                   || (g_party.field.pos.area == MAP_AREA_GINZA_UNDERGROUND
                       && g_party.field.pos.level == 2 && g_party.field.pos.x == 0x13
                       && g_party.field.pos.y == 6)
                   || (g_party.field.pos.area == MAP_AREA_ROPPONGI && g_party.field.pos.level == 1
                       && g_party.field.pos.x == 5 && g_party.field.pos.y == 1)
                   || (g_party.field.pos.area == MAP_AREA_AMEYA_PLAZA
                       && g_party.field.pos.level == 0 && g_party.field.pos.x == 5
                       && g_party.field.pos.y == 0)
                   || (g_party.field.pos.area == MAP_AREA_AMEYA_PLAZA
                       && g_party.field.pos.level == 1 && g_party.field.pos.x == 4
                       && g_party.field.pos.y == 4)) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y212;
            // レジスタンス前線基地・新宿地下街・神田地下街・銀座地下街秘密区・恵比寿ガーデン・浅草地下街・臨海コロシアム以外の薬屋でない場合は連絡して下さい。Takubo
            DebugTrace(
                "\n\203\214\203W\203X\203^"
                "\203\223\203X\221O\220\374\212\356\222n\201E\220V\217h\222n\211\272\212X\201E\220_"
                "\223c\222n\211\272\212X\201E\213\342\215\300\222n\211\272\212X\224\351\226\247\213"
                "\346\201E\214b\224\344\216\365\203K\201["
                "\203f\203\223\201E\220\363\221\220\222n\211\272\212X\201E\227\325\212C\203R\203"
                "\215\203V\203A\203\200\210\310\212O\202\314\226\362\211\256\202\305\202\310\202"
                "\242\217\352\215\207\202\315\230A\227\215\202\265\202\304\211\272\202\263\202\242"
                "\201BTakubo\n"
            );
        } else if ((g_party.field.pos.area == MAP_AREA_HATSUDAI && g_party.field.pos.level == 8
                    && g_party.field.pos.x == 7 && g_party.field.pos.y == 6)
                   || (g_party.field.pos.area == MAP_AREA_MY_CITY && g_party.field.pos.level == 5
                       && g_party.field.pos.x == 0 && g_party.field.pos.y == 1)
                   || (g_party.field.pos.area == MAP_AREA_OCHANOMIZU && g_party.field.pos.level == 6
                       && g_party.field.pos.x == 8 && g_party.field.pos.y == 3)
                   || (g_party.field.pos.area == MAP_AREA_MILLENNIUM_HOSPITAL
                       && g_party.field.pos.level == 1 && g_party.field.pos.x == 4
                       && g_party.field.pos.y == 4)
                   || (g_party.field.pos.area == MAP_AREA_MILLENNIUM_HEADQUARTERS
                       && g_party.field.pos.level == 0 && g_party.field.pos.x == 0
                       && g_party.field.pos.y == 5)) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y212;
            // 初台・マイシティ・御茶ノ水・ミレニアム病院の病院でない場合は連絡して下さい。Takubo
            DebugTrace(
                "\n\217\211\221\344\201E\203}"
                "\203C\203V\203e\203B\201E\214\344\222\203\203m\220\205\201E\203~"
                "\203\214\203j\203A\203\200\225a\211@\202\314\225a\211@"
                "\202\305\202\310\202\242\217\352\215\207\202\315\230A\227\215\202\265\202\304\211"
                "\272\202\263\202\242\201BTakubo\n"
            );
        } else if (g_party.field.pos.area == MAP_AREA_ICHIGAYA && g_party.field.pos.level == 3
                   && g_party.field.pos.x == 1 && g_party.field.pos.y == 4) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y212;
            // 市ヶ谷の受付でない場合は連絡して下さい。Takubo
            DebugTrace(
                "\n\216s\203\226\222J\202\314\216\363\225t\202\305\202\310\202\242\217\352\215\207"
                "\202\315\230A\227\215\202\265\202\304\211\272\202\263\202\242\201BTakubo\n"
            );
        }
    } else if (image == 0x2c) {
        if ((g_party.field.pos.area == MAP_AREA_MY_CITY && g_party.field.pos.level == 0
             && g_party.field.pos.x == 0 && g_party.field.pos.y == 8)
            || (g_party.field.pos.area == MAP_AREA_SHANSHAN_CITY && g_party.field.pos.level == 2
                && g_party.field.pos.x == 5 && g_party.field.pos.y == 4)
            || (g_party.field.pos.area == MAP_AREA_AKIHABARA_STATION_BUILDING
                && g_party.field.pos.level == 2 && g_party.field.pos.x == 4
                && g_party.field.pos.y == 0)
            || (g_party.field.pos.area == MAP_AREA_GINZA_UNDERGROUND && g_party.field.pos.level == 2
                && g_party.field.pos.x == 0x13 && g_party.field.pos.y == 8)
            || (g_party.field.pos.area == MAP_AREA_ROPPONGI && g_party.field.pos.level == 0
                && g_party.field.pos.x == 0xb && g_party.field.pos.y == 1)) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y213;
            // コンピュータショップでない場合は連絡して下さい。Takubo
            DebugTrace(
                "\n\203R\203\223\203s\203\205\201[\203^"
                "\203V\203\207\203b\203v\202\305\202\310\202\242\217\352\215\207\202\315\230A\227"
                "\215\202\265\202\304\211\272\202\263\202\242\201BTakubo\n"
            );
        } else if (g_party.field.pos.area == MAP_AREA_AMEYA_PLAZA && g_party.field.pos.level == 0
                   && g_party.field.pos.x == 1 && g_party.field.pos.y == 1) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y240;
            // アメ屋プラザの病院でない場合は連絡して下さい。Takubo
            DebugTrace(
                "\n\203A\203\201\211\256\203v\203\211\203U\202\314\225a\211@"
                "\202\305\202\310\202\242\217\352\215\207\202\315\230A\227\215\202\265\202\304\211"
                "\272\202\263\202\242\201BTakubo\n"
            );
        }
    } else if (image == 0x4f) {
        if (g_party.field.pos.area == MAP_AREA_GINZA_UNDERGROUND && g_party.field.pos.level == 3
            && g_party.field.pos.x == 8 && g_party.field.pos.y == 5) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y212;
            // 銀座地下街秘密区の薬屋でない場合は連絡して下さい。Takubo
            DebugTrace(
                "\n\213\342\215\300\222n\211\272\212X\224\351\226\247\213\346\202\314\226\362\211"
                "\256\202\305\202\310\202\242\217\352\215\207\202\315\230A\227\215\202\265\202\304"
                "\211\272\202\263\202\242\201BTakubo\n"
            );
        }
    } else if (image == 0x56) {
        if (g_party.field.pos.area == MAP_AREA_ROPPONGI && g_party.field.pos.level == 0
            && g_party.field.pos.x == 5 && g_party.field.pos.y == 3) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y240;
            // 六本木の酒場でない場合は連絡して下さい。Takubo
            DebugTrace(
                "\n\230Z\226{"
                "\226\330\202\314\216\360\217\352\202\305\202\310\202\242\217\352\215\207\202\315"
                "\230A\227\215\202\265\202\304\211\272\202\263\202\242\201BTakubo\n"
            );
        }
    } else if (image == 0x71) {
        if (g_party.field.pos.area == MAP_AREA_SHINAGAWA_HOTEL_ILLUSION
            && g_party.field.pos.level == 0 && g_party.field.pos.x == 4
            && g_party.field.pos.y == 1) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y212;
            // 品川ホテル（幻）のフロントでない場合は連絡して下さい。Takubo
            DebugTrace(
                "\n\225i\220\354\203z\203e\203\213\201i\214\266\201j\202\314\203t\203\215\203\223"
                "\203g\202\305\202\310\202\242\217\352\215\207\202\315\230A\227\215\202\265\202\304"
                "\211\272\202\263\202\242\201BTakubo\n"
            );
        }
    } else if (image == 0x74) {
        if ((g_party.field.pos.area == MAP_AREA_MY_CITY && g_party.field.pos.level == 0
             && g_party.field.pos.x == 3 && g_party.field.pos.y == 6)
            || (g_party.field.pos.area == MAP_AREA_SHANSHAN_CITY && g_party.field.pos.level == 2
                && g_party.field.pos.x == 4 && g_party.field.pos.y == 1)
            || (g_party.field.pos.area == MAP_AREA_KANDA_UNDERGROUND && g_party.field.pos.level == 5
                && g_party.field.pos.x == 6 && g_party.field.pos.y == 8)
            || (g_party.field.pos.area == MAP_AREA_OCHANOMIZU && g_party.field.pos.level == 6
                && g_party.field.pos.x == 2 && g_party.field.pos.y == 0)
            || (g_party.field.pos.area == MAP_AREA_AKIHABARA_STATION_BUILDING
                && g_party.field.pos.level == 2 && g_party.field.pos.x == 3
                && g_party.field.pos.y == 4)
            || (g_party.field.pos.area == MAP_AREA_GINZA_UNDERGROUND && g_party.field.pos.level == 2
                && g_party.field.pos.x == 0xd && g_party.field.pos.y == 1)
            || (g_party.field.pos.area == MAP_AREA_EBISU_GARDEN && g_party.field.pos.level == 0
                && g_party.field.pos.x == 0xd && g_party.field.pos.y == 0xc)) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y240;
            // マイシティ・シャンシャンシティ２・神田地下街・御茶ノ水・秋葉原・銀座地下街・恵比寿ガーデンプレイスの酒場でない場合は連絡して下さい。Takubo
            DebugTrace(
                "\n\203}"
                "\203C\203V\203e\203B\201E\203V\203\203\203\223\203V\203\203\203\223\203V\203e\203B"
                "\202Q\201E\220_"
                "\223c\222n\211\272\212X\201E\214\344\222\203\203m\220\205\201E\217H\227t\214\264"
                "\201E\213\342\215\300\222n\211\272\212X\201E\214b\224\344\216\365\203K\201["
                "\203f\203\223\203v\203\214\203C\203X\202\314\216\360\217\352\202\305\202\310\202"
                "\242\217\352\215\207\202\315\230A\227\215\202\265\202\304\211\272\202\263\202\242"
                "\201BTakubo\n"
            );
        }
    } else if (image == 0x76) {
        if (g_party.field.pos.area == MAP_AREA_RINKAI_COLISEUM && g_party.field.pos.level == 1
            && g_party.field.pos.x == 2 && g_party.field.pos.y == 0) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y240;
            // 臨海コロシアムの病院でない場合は連絡して下さい。Takubo
            DebugTrace(
                "\n\227\325\212C\203R\203\215\203V\203A\203\200\202\314\225a\211@"
                "\202\305\202\310\202\242\217\352\215\207\202\315\230A\227\215\202\265\202\304\211"
                "\272\202\263\202\242\201BTakubo\n"
            );
        }
    } else if (image == 0x78) {
        if ((g_party.field.pos.area == MAP_AREA_KANDA_UNDERGROUND && g_party.field.pos.level == 5
             && g_party.field.pos.x == 2 && g_party.field.pos.y == 9)
            || (g_party.field.pos.area == MAP_AREA_GINZA_UNDERGROUND && g_party.field.pos.level == 2
                && g_party.field.pos.x == 0x13 && g_party.field.pos.y == 4)) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y240;
            // 神田地下街・銀座地下街の病院でない場合は連絡して下さい。Takubo
            DebugTrace(
                "\n\220_"
                "\223c\222n\211\272\212X\201E\213\342\215\300\222n\211\272\212X\202\314\225a\211@"
                "\202\305\202\310\202\242\217\352\215\207\202\315\230A\227\215\202\265\202\304\211"
                "\272\202\263\202\242\201BTakubo\n"
            );
        }
    } else if (image == 0x79) {
        if ((g_party.field.pos.area == MAP_AREA_SHINJUKU_UNDERGROUND && g_party.field.pos.level == 1
             && g_party.field.pos.x == 7 && g_party.field.pos.y == 0x12)
            || (g_party.field.pos.area == MAP_AREA_MY_CITY && g_party.field.pos.level == 5
                && g_party.field.pos.x == 4 && g_party.field.pos.y == 0xd)
            || (g_party.field.pos.area == MAP_AREA_SHANSHAN_CITY && g_party.field.pos.level == 0
                && g_party.field.pos.x == 0xf && g_party.field.pos.y == 1)
            || (g_party.field.pos.area == MAP_AREA_SHANSHAN_CITY && g_party.field.pos.level == 5
                && g_party.field.pos.x == 0xf && g_party.field.pos.y == 1)
            || (g_party.field.pos.area == MAP_AREA_KANDA_UNDERGROUND && g_party.field.pos.level == 5
                && g_party.field.pos.x == 1 && g_party.field.pos.y == 5)
            || (g_party.field.pos.area == MAP_AREA_OCHANOMIZU && g_party.field.pos.level == 5
                && g_party.field.pos.x == 4 && g_party.field.pos.y == 2)
            || (g_party.field.pos.area == MAP_AREA_AKIHABARA_STATION_BUILDING
                && g_party.field.pos.level == 2 && g_party.field.pos.x == 9
                && g_party.field.pos.y == 4)
            || (g_party.field.pos.area == MAP_AREA_GINZA_UNDERGROUND && g_party.field.pos.level == 2
                && g_party.field.pos.x == 0xa && g_party.field.pos.y == 9)
            || (g_party.field.pos.area == MAP_AREA_EBISU_GARDEN && g_party.field.pos.level == 0
                && g_party.field.pos.x == 0xc && g_party.field.pos.y == 9)
            || (g_party.field.pos.area == MAP_AREA_ROPPONGI && g_party.field.pos.level == 0
                && g_party.field.pos.x == 9 && g_party.field.pos.y == 1)
            || (g_party.field.pos.area == MAP_AREA_ASAKUSA_SUBWAY_BUILDING
                && g_party.field.pos.level == 0 && g_party.field.pos.x == 1
                && g_party.field.pos.y == 4)
            || (g_party.field.pos.area == MAP_AREA_AMEYA_PLAZA && g_party.field.pos.level == 0
                && g_party.field.pos.x == 5 && g_party.field.pos.y == 9)
            || (g_party.field.pos.area == MAP_AREA_SHIBUYA && g_party.field.pos.level == 2
                && g_party.field.pos.x == 9 && g_party.field.pos.y == 0xd)) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y218;
            // 臨海コロシアム以外の武器屋でない場合は連絡して下さい。Takubo
            DebugTrace(
                "\n\227\325\212C\203R\203\215\203V\203A\203\200\210\310\212O\202\314\225\220\212"
                "\355\211\256\202\305\202\310\202\242\217\352\215\207\202\315\230A\227\215\202\265"
                "\202\304\211\272\202\263\202\242\201BTakubo\n"
            );
        } else if ((g_party.field.pos.area == MAP_AREA_SHINJUKU_UNDERGROUND
                    && g_party.field.pos.level == 1 && g_party.field.pos.x == 7
                    && g_party.field.pos.y == 0x14)
                   || (g_party.field.pos.area == MAP_AREA_MY_CITY && g_party.field.pos.level == 5
                       && g_party.field.pos.x == 3 && g_party.field.pos.y == 7)
                   || (g_party.field.pos.area == MAP_AREA_SHANSHAN_CITY
                       && g_party.field.pos.level == 0 && g_party.field.pos.x == 0xf
                       && g_party.field.pos.y == 5)
                   || (g_party.field.pos.area == MAP_AREA_KANDA_UNDERGROUND
                       && g_party.field.pos.level == 5 && g_party.field.pos.x == 0
                       && g_party.field.pos.y == 9)
                   || (g_party.field.pos.area == MAP_AREA_OCHANOMIZU && g_party.field.pos.level == 4
                       && g_party.field.pos.x == 4 && g_party.field.pos.y == 4)
                   || (g_party.field.pos.area == MAP_AREA_AKIHABARA_STATION_BUILDING
                       && g_party.field.pos.level == 1 && g_party.field.pos.x == 9
                       && g_party.field.pos.y == 4)
                   || (g_party.field.pos.area == MAP_AREA_GINZA_UNDERGROUND
                       && g_party.field.pos.level == 2 && g_party.field.pos.x == 9
                       && g_party.field.pos.y == 3)
                   || (g_party.field.pos.area == MAP_AREA_ROPPONGI && g_party.field.pos.level == 0
                       && g_party.field.pos.x == 7 && g_party.field.pos.y == 1)
                   || (g_party.field.pos.area == MAP_AREA_ASAKUSA_SUBWAY_BUILDING
                       && g_party.field.pos.level == 1 && g_party.field.pos.x == 6
                       && g_party.field.pos.y == 6)
                   || (g_party.field.pos.area == MAP_AREA_AMEYA_PLAZA
                       && g_party.field.pos.level == 0 && g_party.field.pos.x == 7
                       && g_party.field.pos.y == 0xd)
                   || (g_party.field.pos.area == MAP_AREA_SHIBUYA && g_party.field.pos.level == 2
                       && g_party.field.pos.x == 9 && g_party.field.pos.y == 0xb)) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y230;
            // 臨海コロシアム・六本木以外の防具屋でない場合は連絡して下さい。Takubo
            DebugTrace(
                "\n\227\325\212C\203R\203\215\203V\203A\203\200\201E\230Z\226{"
                "\226\330\210\310\212O\202\314\226h\213\357\211\256\202\305\202\310\202\242\217\352"
                "\215\207\202\315\230A\227\215\202\265\202\304\211\272\202\263\202\242\201BTakubo\n"
            );
        } else if ((g_party.field.pos.area == MAP_AREA_SHINJUKU_UNDERGROUND
                    && g_party.field.pos.level == 1 && g_party.field.pos.x == 4
                    && g_party.field.pos.y == 0xf)
                   || (g_party.field.pos.area == MAP_AREA_MY_CITY && g_party.field.pos.level == 0
                       && g_party.field.pos.x == 0 && g_party.field.pos.y == 4)
                   || (g_party.field.pos.area == MAP_AREA_SHANSHAN_CITY
                       && g_party.field.pos.level == 0 && g_party.field.pos.x == 0x11
                       && g_party.field.pos.y == 1)
                   || (g_party.field.pos.area == MAP_AREA_KANDA_UNDERGROUND
                       && g_party.field.pos.level == 5 && g_party.field.pos.x == 0
                       && g_party.field.pos.y == 7)
                   || (g_party.field.pos.area == MAP_AREA_OCHANOMIZU && g_party.field.pos.level == 5
                       && g_party.field.pos.x == 5 && g_party.field.pos.y == 5)
                   || (g_party.field.pos.area == MAP_AREA_AKIHABARA_STATION_BUILDING
                       && g_party.field.pos.level == 2 && g_party.field.pos.x == 0xc
                       && g_party.field.pos.y == 4)
                   || (g_party.field.pos.area == MAP_AREA_GINZA_UNDERGROUND
                       && g_party.field.pos.level == 2 && g_party.field.pos.x == 8
                       && g_party.field.pos.y == 9)
                   || (g_party.field.pos.area == MAP_AREA_EBISU_GARDEN
                       && g_party.field.pos.level == 0 && g_party.field.pos.x == 0xe
                       && g_party.field.pos.y == 6)
                   || (g_party.field.pos.area == MAP_AREA_ROPPONGI && g_party.field.pos.level == 0
                       && g_party.field.pos.x == 0xd && g_party.field.pos.y == 1)
                   || (g_party.field.pos.area == MAP_AREA_ASAKUSA_SUBWAY_BUILDING
                       && g_party.field.pos.level == 0 && g_party.field.pos.x == 6
                       && g_party.field.pos.y == 5)
                   || (g_party.field.pos.area == MAP_AREA_ASAKUSA_SUBWAY_BUILDING
                       && g_party.field.pos.level == 3 && g_party.field.pos.x == 6
                       && g_party.field.pos.y == 6)
                   || (g_party.field.pos.area == MAP_AREA_AMEYA_PLAZA
                       && g_party.field.pos.level == 0 && g_party.field.pos.x == 2
                       && g_party.field.pos.y == 0xd)
                   || (g_party.field.pos.area == MAP_AREA_RESISTANCE_FRONTLINE_BASE
                       && g_party.field.pos.level == 3 && g_party.field.pos.x == 0xd
                       && g_party.field.pos.y == 8)) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y213;
            // 初台以外の道具屋＆レジスタンス前線基地の薬屋でない場合は連絡して下さい。Takubo
            DebugTrace(
                "\n\217\211\221\344\210\310\212O\202\314\223\271\213\357\211\256\201\225\203\214"
                "\203W\203X\203^"
                "\203\223\203X\221O\220\374\212\356\222n\202\314\226\362\211\256\202\305\202\310"
                "\202\242\217\352\215\207\202\315\230A\227\215\202\265\202\304\211\272\202\263\202"
                "\242\201BTakubo\n"
            );
        } else if ((g_party.field.pos.area == MAP_AREA_SHINJUKU_UNDERGROUND
                    && g_party.field.pos.level == 1 && g_party.field.pos.x == 4
                    && g_party.field.pos.y == 0x11)
                   || (g_party.field.pos.area == MAP_AREA_KANDA_UNDERGROUND
                       && g_party.field.pos.level == 5 && g_party.field.pos.x == 5
                       && g_party.field.pos.y == 4)
                   || (g_party.field.pos.area == MAP_AREA_EBISU_GARDEN
                       && g_party.field.pos.level == 0 && g_party.field.pos.x == 6
                       && g_party.field.pos.y == 5)
                   || (g_party.field.pos.area == MAP_AREA_ASAKUSA_SUBWAY_BUILDING
                       && g_party.field.pos.level == 0 && g_party.field.pos.x == 5
                       && g_party.field.pos.y == 7)) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y218;
            // 新宿地下街・神田地下街・恵比寿ガーデン・浅草地下鉄ビルの薬屋でない場合は連絡して下さい。Takubo
            DebugTrace(
                "\n\220V\217h\222n\211\272\212X\201E\220_"
                "\223c\222n\211\272\212X\201E\214b\224\344\216\365\203K\201["
                "\203f\203\223\201E\220\363\221\220\222n\211\272\223S\203r\203\213\202\314\226\362"
                "\211\256\202\305\202\310\202\242\217\352\215\207\202\315\230A\227\215\202\265\202"
                "\304\211\272\202\263\202\242\201BTakubo\n"
            );
        }
    } else if (image == 0x7f) {
        if (g_party.field.pos.area == MAP_AREA_RINKAI_COLISEUM && g_party.field.pos.level == 1
            && g_party.field.pos.x == 1 && g_party.field.pos.y == 5) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y213;
            // 臨海コロシアムの道具屋でない場合は連絡して下さい。Takubo
            DebugTrace(
                "\n\227\325\212C\203R\203\215\203V\203A\203\200\202\314\223\271\213\357\211\256\202"
                "\305\202\310\202\242\217\352\215\207\202\315\230A\227\215\202\265\202\304\211\272"
                "\202\263\202\242\201BTakubo\n"
            );
        } else if (g_party.field.pos.area == MAP_AREA_RINKAI_COLISEUM
                   && g_party.field.pos.level == 1 && g_party.field.pos.x == 1
                   && g_party.field.pos.y == 9) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y213;
            // 臨海コロシアムの武器屋でない場合は連絡して下さい。Takubo
            DebugTrace(
                "\n\227\325\212C\203R\203\215\203V\203A\203\200\202\314\225\220\212\355\211\256\202"
                "\305\202\310\202\242\217\352\215\207\202\315\230A\227\215\202\265\202\304\211\272"
                "\202\263\202\242\201BTakubo\n"
            );
        } else if (g_party.field.pos.area == MAP_AREA_RINKAI_COLISEUM
                   && g_party.field.pos.level == 1 && g_party.field.pos.x == 6
                   && g_party.field.pos.y == 1) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y225;
            // 臨海コロシアムの防具屋でない場合は連絡して下さい。Takubo
            DebugTrace(
                "\n\227\325\212C\203R\203\215\203V\203A\203\200\202\314\226h\213\357\211\256\202"
                "\305\202\310\202\242\217\352\215\207\202\315\230A\227\215\202\265\202\304\211\272"
                "\202\263\202\242\201BTakubo\n"
            );
        }
    } else if (image == 0xc7) {
        if (g_party.field.pos.area == MAP_AREA_ENTERTAINMENT_DISTRICT
            && g_party.field.pos.level == 0 && g_party.field.pos.x == 6
            && g_party.field.pos.y == 1) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y213;
            // 大歓楽街の酒場でない場合は連絡して下さい。Takubo
            DebugTrace(
                "\n\221\345\212\275\212y\212X\202\314\216\360\217\352\202\305\202\310\202\242\217"
                "\352\215\207\202\315\230A\227\215\202\265\202\304\211\272\202\263\202\242\201BTaku"
                "bo\n"
            );
        } else if (g_party.field.pos.area == MAP_AREA_ROPPONGI && g_party.field.pos.level == 0
                   && g_party.field.pos.x == 7 && g_party.field.pos.y == 1) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y225;
            // 六本木の防具屋でない場合は連絡して下さい。Takubo
            DebugTrace(
                "\n\230Z\226{"
                "\226\330\202\314\226h\213\357\211\256\202\305\202\310\202\242\217\352\215\207\202"
                "\315\230A\227\215\202\265\202\304\211\272\202\263\202\242\201BTakubo\n"
            );
        }
    } else if (image == -0x1d9e && arg == 3 && g_party.field.pos.area == MAP_AREA_OHANAYASHIKI
               && g_party.field.pos.x == 5 && g_party.field.pos.y == 0xb) {
        image = -0x176e;
        arg = 0;
        // 御花屋敷のオサキ狐イベントでない場合は連絡して下さい。Takubo
        DebugTrace(
            "\n\214\344\211\324\211\256\225~"
            "\202\314\203I\203T\203L\214\317\203C\203x\203\223\203g\202\305\202\310\202\242\217\352"
            "\215\207\202\315\230A\227\215\202\265\202\304\211\272\202\263\202\242\201BTakubo\n"
        );
    }

    LoadSpriteImage(slot, image, arg);
    return false;
}

RVA(0x0003a250, 0xf8)
b16 OpPlaceSprite(i16 variant) {
    i16 slot = ReadScriptValue();
    i16 frame = ReadScriptValue();
    i16 x = ReadScriptValue();
    i16 y = ReadScriptValue();
    i16 image = ReadScriptValue();
    switch (g_shopKind) {
        case SPRITE_OVERRIDE_IMAGE_SLOT_ONE:
            image = slot = 1;
            g_shopKind = SPRITE_OVERRIDE_NONE;
            break;
        case SPRITE_OVERRIDE_IMAGE_SLOT_ZERO:
            image = slot = 0;
            g_shopKind = SPRITE_OVERRIDE_NONE;
            break;
        case SPRITE_OVERRIDE_RAISE_MATCHING:
            if (slot == 1 && image == 1 && x == 40 && y == 235) {
                y = 190;
            }
            g_shopKind = SPRITE_OVERRIDE_NONE;
            break;
        case SPRITE_OVERRIDE_X40_Y240:
            x = 40;
            y = 240;
            g_shopKind = SPRITE_OVERRIDE_NONE;
            break;
        case SPRITE_OVERRIDE_X40_Y213:
            x = 40;
            y = 213;
            g_shopKind = SPRITE_OVERRIDE_NONE;
            break;
        case SPRITE_OVERRIDE_X40_Y225:
            x = 40;
            y = 225;
            g_shopKind = SPRITE_OVERRIDE_NONE;
            break;
        case SPRITE_OVERRIDE_X40_Y218:
            x = 40;
            y = 218;
            g_shopKind = SPRITE_OVERRIDE_NONE;
            break;
        case SPRITE_OVERRIDE_X40_Y230:
            x = 40;
            y = 230;
            g_shopKind = SPRITE_OVERRIDE_NONE;
            break;
        case SPRITE_OVERRIDE_X40_Y212:
            x = 40;
            y = 212;
            g_shopKind = SPRITE_OVERRIDE_NONE;
            break;
    }
    PlaceSprite(image, slot, frame, x, y);
    return false;
}

RVA(0x0003a350, 0x12)
b16 OpHideSprite(void) {
    UnplaceSprite(ReadScriptValue());
    return false;
}

RVA(0x0003a370, 0x36)
void OpFadeIn(void) {
    i16 whiteVariant = ReadScriptValue();
    i16 framesPerAlphaStep = ReadScriptValue();
    framesPerAlphaStep = max(SCRIPT_FADE_MIN_FRAMES_PER_ALPHA_STEP, framesPerAlphaStep);
    if (!whiteVariant) {
        StartScreenFade(SCREEN_FADE_FROM_BLACK, framesPerAlphaStep);
    } else {
        StartScreenFade(SCREEN_FADE_FROM_WHITE, framesPerAlphaStep);
    }
}

RVA(0x0003a3b0, 0x36)
void OpFadeOut(void) {
    i16 whiteVariant = ReadScriptValue();
    i16 framesPerAlphaStep = ReadScriptValue();
    framesPerAlphaStep = max(SCRIPT_FADE_MIN_FRAMES_PER_ALPHA_STEP, framesPerAlphaStep);
    if (!whiteVariant) {
        StartScreenFade(SCREEN_FADE_TO_BLACK, framesPerAlphaStep);
    } else {
        StartScreenFade(SCREEN_FADE_TO_WHITE, framesPerAlphaStep);
    }
}

RVA(0x0003a3f0, 0x4e)
void OpRefreshFieldScreen(void) {
    i16 state = SaveDrawState();
    i16 option = ReadScriptValue();
    FieldScreenNop(option & 7);
    if (!(option & 0x10)) {
        DrawInfoBar(1, false);
    }
    RestoreDrawState(state);
    if (GetSpriteMode() == SPRITE_LAYERS_PARTY_AND_TEXT) {
        ResetSprites(SPRITE_LAYERS_ALL);
    }
}

RVA(0x0003a440, 0x57)
void OpFadeOutAndClear(void) {
    ReadScriptValue();
    ReadScriptValue();
    StartScreenFade(SCREEN_FADE_TO_BLACK, SCRIPT_FADE_CLEAR_FRAMES_PER_ALPHA_STEP);
    FinishScreenFade();
    if (g_party.field.pos.area == MAP_AREA_HATSUDAI && g_party.field.pos.level == 8
        && g_party.field.pos.x == 2 && g_party.field.pos.y == 1
        && GetRenderMode() == RENDER_MODE_SCENE) {
        ResetSprites(SPRITE_LAYERS_PARTY_AND_TEXT);
    }
}

RVA(0x0003a4a0, 0x10)
void OpResetMask(void) {
    ResetMask(ReadScriptValue());
}

// @identity-TODO: the frame, mode and final option are passed to an empty
// Windows blitter; their original drawing roles remain unrecovered.
RVA(0x0003a4b0, 0x73)
void OpDrawImage(void) {
    i16 index = ReadScriptValue();
    i16 frame = ReadScriptValue();
    i16 x = ReadScriptValue();
    i16 y = ReadScriptValue();
    i16 mode = ReadScriptValue();
    i16 option = ReadScriptValue();
    u32 image = GetSceneEntry(index);
    if (image) {
        BlitScriptImage(GetPlaneViewport(0), image, frame, x - 40, y - 112, mode, 1, option);
    }
}

RVA(0x0003a530, 0x80)
void OpFillScreenCells(void) {
    CellRow cell[VRAM_CELL_ROWS];
    u8 mask[VRAM_CELL_ROWS];
    i16 masked = ReadScriptValue();
    i16 color;
    i16 state;
    i16 x, y;
    ReadScriptValue();
    color = ReadScriptValue() & 15;
    state = SaveCellState();
    for (y = 0; y < 400; y += VRAM_CELL_ROWS) {
        for (x = 0; x < 80; x++) {
            FillCell(cell, color);
            if (masked) {
                ReadMaskColumn(mask, x, y);
                AndCellMask(cell, mask);
            }
        }
    }
    RestoreScreenState(state);
}

RVA(0x0003a5b0, 0x8d)
void OpMaskScreenCells(void) {
    CellRow cell[VRAM_CELL_ROWS];
    u8 mask[VRAM_CELL_ROWS];
    i16 state = SaveCellState();
    i16 masked = ReadScriptValue();
    i16 x, y;
    ReadScriptValue();
    for (y = 0; y < 400; y += VRAM_CELL_ROWS) {
        for (x = 0; x < 80; x++) {
            if (masked) {
                ReadMaskColumn(mask, x, y);
                AndCellMask(cell, mask);
            } else {
                i16 row;
                memset(mask, 0xff, sizeof(mask));
                for (row = 0; row < VRAM_CELL_ROWS; row++) {
                    cell[row].mask = mask[row];
                }
            }
        }
    }
    RestoreScreenState(state);
}

RVA(0x0003a640, 0x10)
void OpEnableBackground(void) {
    ShowScenePicture();
    OrSceneFlags(7);
}

// @identity-TODO: Reads a value operand and a variable index and does nothing else (a Windows
// stub of a PC-98 opcode); the PC-98 overlay would name it.
RVA(0x0003a650, 0xa)
void OpSkipValueAndVar(void) {
    ReadScriptValue();
    ReadLongVarIndex();
}

RVA(0x0003a660, 0x7d)
void OpPollMouseClick(void) {
    i16 resultIndex = ReadLongVarIndex();
    i16 xIndex = ReadLongVarIndex();
    i16 yIndex = ReadLongVarIndex();
    i16 inputB = ReadScriptValue();
    i16 inputC = ReadScriptValue();
    i16 inputA = ReadScriptValue();
    i16 x, y;
    SetScriptLongVar(resultIndex, PollRewardClick(inputA, inputB, inputC, &x, &y));
    SetScriptLongVar(xIndex, x);
    SetScriptLongVar(yIndex, y);
}

RVA(0x0003a6e0, 0x23)
void OpPlayAnimation(void) {
    i16 animation = ReadScriptValue();
    i16 x = ReadScriptValue();
    i16 y = ReadScriptValue();
    PushScriptAnimation(animation, x, y);
}

RVA(0x0003a710, 0x30)
void OpSwapScreenState(void) {
    i16 token = ReadScriptValue();
    i16 index = ReadLongVarIndex();
    i16 previous = SaveScreenState();
    RestoreScreenState(token);
    SetScriptLongVar(index, previous);
}

RVA(0x0003a740, 0xc)
void SetWindowOption(GZ_ENUM_PARAM(MouseCancelMode, i16) option) {
    g_windowOption = option;
}

RVA(0x0003a750, 0xa1)
b16 OpBeginChoices(i16 window) {
    i16 width;
    TextPoint size;
    PushTextDelay(0);
    s_choiceIndex = -1;
    width = ReadScriptValue();
    g_inChoices = true;
    size = GetTextPlaneSize(window);
    s_choiceTop = GetTextPlaneCursorY(window);
    size.x -= GetActiveTextPlaneIndent(window);
    width += 2;
    s_choiceColumns = size.x / width;
    if (s_choiceColumns < 1) {
        s_choiceColumns = 1;
    }
    s_choiceColumnWidth = size.x / s_choiceColumns;
    s_choices = FreeScriptChoices(s_choices);
    return false;
}

RVA(0x0003a800, 0x6f)
b16 FinishScriptChoice(i16 window) {
    if (s_choiceIndex >= 0) {
        ScriptChoice* choice = AppendScriptChoice(&s_choices);
        choice->x = s_choiceX;
        choice->y = s_choiceY;
        choice->width = GetTextPlaneCursorX(window) - choice->x;
        choice->value = s_choiceIndex;
        choice->disabled = s_choiceDisabled;
    }
    s_choiceIndex++;
    return false;
}

RVA(0x0003a870, 0x12e)
b16 OpNextChoice(const i16 window) {
    i32 columnIndex;
    i32 rowIndex;
    i16 x, y;
    ScriptChoice* choice = s_choices;
    const TextPoint size = GetTextPlaneSize(window);
    const i16 lineStep = GetTextPlaneLineStep(window);
    FinishScriptChoice(window);
    for (;;) {
        const i16 columns = s_choiceColumns;
        columnIndex = s_choiceIndex % columns;
        rowIndex = s_choiceIndex / columns;
        x = columnIndex * s_choiceColumnWidth;
        y = rowIndex;
        x += GetActiveTextPlaneIndent(window);
        y = lineStep * y + s_choiceTop;
        if (y < size.y) {
            break;
        }
        for (; choice; choice = choice->next) {
            choice->y -= lineStep;
        }
        s_choiceTop -= lineStep;
        ScrollTextWindowLine(window);
    }
    SetTextPlaneCursor(window, x, y);
    s_choiceX = GetTextPlaneCursorX(window);
    s_choiceY = GetTextPlaneCursorY(window);
    s_choiceDisabled = 0;
    return false;
}

RVA(0x0003a9a0, 0x1f)
b16 OpEndChoices(i16 window) {
    FinishScriptChoice(window);
    PopTextDelay();
    g_inChoices = false;
    return false;
}

RVA(0x0003a9c0, 0x26)
b16 OpRunChoiceMenu(i16 window) {
    s_choices = PushScriptChoiceMenu(s_choices, window, 0, g_windowOption);
    return false;
}

// @identity-TODO: 0x919ee is copied from 0x919e0 by 0xa050 when that id's record level lies in
// a range; what the id selects is unproven.
RVA(0x0003a9f0, 0x17)
void OpGetSelectedObjectId(void) {
    i16 index = ReadLongVarIndex();
    SetScriptLongVar(index, g_selectedObjectId);
}

// @identity-TODO: 0x919e0 is set by 0xa050 from 0x585a0 (id of the entry indexed by 0x6b4e0 in
// 0x8802c); that it is the object under the cursor is inferred.
RVA(0x0003aa10, 0x17)
void OpGetHoveredObjectId(void) {
    i16 index = ReadLongVarIndex();
    SetScriptLongVar(index, g_hoveredObjectId);
}

// A fresh block: its code handle holds the 256 ranges, each one zero byte.
RVA(0x0003aa30, 0x59)
ScriptBlock* NewScriptBlock(void) {
    ScriptBlock* block = AllocCleared(1, sizeof(ScriptBlock));
    ScriptCode* code;
    u16 i;
    block->code = AllocArrayHandle(1, SCRIPT_CODE_INITIAL_BYTES);
    code = HandleWritePtr(block->code);
    for (i = 0; i < SCRIPT_ENTRY_COUNT; i++) {
        GetScriptRange(code, i)->offset = i + SCRIPT_CODE_TABLE_BYTES;
        GetScriptRange(code, i)->length = 1;
        code->bytes[i] = 0;
    }
    return block;
}

// Reads a script block from `file` (allocating the block when NULL): its
// byte size (the decryption seed), an entry count and the entries.
RVA(0x0003aa90, 0x7b)
ScriptBlock* ReadScriptBlock(ScriptBlock* block, FILE* file) {
    u16 size;
    u16 count;
    if (block == NULL) {
        block = NewScriptBlock();
    }
    if ((u16)fread(&size, 2, 1, file) >= 1) {
        SetCryptKey(size);
        count = ReadCryptWord(file);
        size -= 2;
        for (; count > 0; count--) {
            size -= ReadScriptEntry(block, file);
        }
    }
    return block;
}

// Reads one entry: its number and length, then its code into the block. A
// length of 0xffff adds an event-flag condition and the real length; an entry
// whose flag does not match is skipped. Returns the bytes consumed.
RVA(0x0003ab10, 0xab)
u16 ReadScriptEntry(ScriptBlock* block, FILE* fp) {
    u8 entry = ReadCryptByte(fp);
    u16 length = ReadCryptWord(fp);
    u16 headerBytes = SCRIPT_ENTRY_HEADER_BYTES;
    u8 bank;
    u8 index;
    if (length == SCRIPT_ENTRY_CONDITIONAL_LENGTH) {
        bank = ReadCryptByte(fp);
        index = ReadCryptByte(fp);
        length = ReadCryptWord(fp);
        headerBytes = SCRIPT_ENTRY_CONDITIONAL_HEADER_BYTES;
        if (!IsEventFlagConditionFalse(bank, index)) {
            SkipBytes(fp, length);
            return length + SCRIPT_ENTRY_CONDITIONAL_HEADER_BYTES;
        }
    }
    ReadCryptBytes(fp, length, ResizeScriptEntry(block, entry, length));
    return length + headerBytes;
}

// Resizes entry `entry`'s code to `length` bytes (at least 1), moving the
// code after it; returns the entry's code.
RVA(0x0003abc0, 0xd0)
u8* ResizeScriptEntry(ScriptBlock* block, i16 entry, i16 length) {
    ScriptCode* code;
    i32 size;
    i16 i;
    i16 delta;
    if (length == 0) {
        length = 1;
    }
    code = HandleWritePtr(block->code);
    size = SCRIPT_CODE_TABLE_BYTES;
    for (i = 0; i < SCRIPT_ENTRY_COUNT; i++) {
        size += GetScriptRange(code, i)->length;
    }
    delta = length - GetScriptRange(code, entry)->length;
    if (delta < 0) {
        code = HandleWritePtr(block->code);
        ShiftScriptEntries(code, entry, delta, size);
        block->code = ResizeHandle(block->code, size + delta);
    } else if (delta > 0) {
        block->code = ResizeHandle(block->code, size + delta);
        code = HandleWritePtr(block->code);
        ShiftScriptEntries(code, entry, delta, size);
    }
    code = HandleWritePtr(block->code);
    return OffsetBy(code, GetScriptRange(code, entry)->offset);
}

// Moves the code after entry `entry` by `delta` bytes (of `size` in use) and
// updates its length and the later offsets.
// @early-stop referent only: the bytes are identical; the move's call resolves
// to _memmove here and to the unnamed FUN_0045ad50 in retail (memcpy and
// memmove share that address in the static-library map).
RVA(0x0003ac90, 0x83)
void ShiftScriptEntries(ScriptCode* code, i16 entry, i16 delta, u16 size) {
    u16 end = GetScriptRange(code, entry)->length + GetScriptRange(code, entry)->offset;
    u8* src = OffsetBy(code, end);
    u8* dst = OffsetBy(code, end + delta);
    u16 count = size - end;
    i16 i;
    if (count != 0) {
        memmove(dst, src, count);
        GetScriptRange(code, entry)->length += delta;
        for (i = entry + 1; i < SCRIPT_ENTRY_COUNT; i++) {
            GetScriptRange(code, i)->offset += delta;
        }
    }
}

// Loads script data file `file` into `block` (a new block when NULL).
RVA(0x0003ad20, 0x38)
ScriptBlock* LoadScriptBlock(ScriptBlock* block, i16 file) {
    FILE* fp = OpenDataFile(file, DATA_FILE_SCRIPT, 0);
    block = ReadScriptBlock(block, fp);
    block->id = file;
    CloseDataFile(fp);
    return block;
}

RVA(0x0003ad60, 0x24)
ScriptBlock* FreeScriptBlock(ScriptBlock* block) {
    if (!block) {
        return NULL;
    }
    FreeHandle(block->code);
    return FreeBlock(block);
}

// Scrolls the window by the operand's number of lines.
RVA(0x0003ad90, 0x22)
void OpScrollWindow(i16 window) {
    i16 lines = ReadScriptValue();
    while (lines) {
        ScrollTextWindowLine(window);
        lines--;
    }
}

RVA(0x0003adc0, 0x24)
void OpGetWindowScrollTop(i16 window) {
    i16 index = ReadLongVarIndex();
    SetScriptLongVar(index, GetTextPlaneHeaderRows(window));
}

RVA(0x0003adf0, 0x1f)
void OpSetWindowScrollTop(i16 window) {
    SetTextWindowScrollTop(window, ReadScriptValue());
    SetTextPeriod(window);
}

RVA(0x0003ae10, 0x24)
void OpGetWindowIndent(i16 window) {
    i16 index = ReadLongVarIndex();
    SetScriptLongVar(index, GetTextPlaneIndent(window));
}

RVA(0x0003ae40, 0x14)
void OpSetWindowIndent(i16 window) {
    SetTextPlaneIndent(window, ReadScriptValue());
}

RVA(0x0003ae60, 0x24)
void OpGetWindowScrollStep(i16 window) {
    i16 index = ReadLongVarIndex();
    SetScriptLongVar(index, GetTextPlaneLineStep(window));
}

// @identity-TODO: 0x52b80 ignores the value operand and always stores 1; whether the opcode was
// meant to set the step is unproven.
RVA(0x0003ae90, 0x1f)
void OpSetWindowScrollStep(i16 window) {
    ResetTextPlaneLineStep(window, ReadScriptValue());
    SetTextPeriod(window);
}

// Stores the window's cursor column and row into two variables.
RVA(0x0003aeb0, 0x43)
void OpGetWindowCursor(i16 window) {
    i16 index = ReadLongVarIndex();
    SetScriptLongVar(index, GetTextPlaneCursorX(window));
    index = ReadLongVarIndex();
    SetScriptLongVar(index, GetTextPlaneCursorY(window));
}

RVA(0x0003af00, 0x1e)
void OpSetWindowCursor(i16 window) {
    i16 x = ReadScriptValue();
    SetTextPlaneCursor(window, x, ReadScriptValue());
}

// Lets the field objects move again, remembering whether they were frozen.
RVA(0x0003af20, 0x11)
void ThawObjectsForScript(void) {
    s_objectsWereFrozen = ExchangeObjectsFrozen(0);
}

RVA(0x0003af40, 0x5a)
void StartDebugScene(i16 scene, i16 arg, i16 phase) {
    if (scene == 0xe0) {
        StartActorScene(0xe0, arg, 1, GetFieldActor(0));
        return;
    }
    PushGameState(GAME_STATE_SCRIPT_SCENE);
    SetGamePhase(phase);
    s_pendingScene = scene;
    s_pendingSceneEntry = arg;
}

// Clears a message window and repaints it (mode 4 with a message hook,
// else 3), then clears the text period.
RVA(0x0003afa0, 0x3c)
void ClearMessageWindow(i16 window) {
    ClearTextPlane(window);
    if (IsTextMessageHookEnabled()) {
        RepaintTextPlane(window, 4);
        ClearTextPeriod();
    } else {
        RepaintTextPlane(window, 3);
        ClearTextPeriod();
    }
}

RVA(0x0003afe0, 0x258)
b16 RunScriptScene(void) {
    i16 window = GetGamePhase();
    switch (GetGameStep()) {
        case SCRIPT_SCENE_STEP_ADVANCE_TEXT:
            NextGameStep();
            AdvanceScriptTextWindow(window);
            break;
        case SCRIPT_SCENE_STEP_START:
            ClearFlagBank(EVENT_FLAG_BANK_SCRATCH);
            UnplaceAllSprites();
            NextGameStep();
            NextGameStep();
            ResetTextStateDelayed();
            ResetTextPlaneLineStep(window, 2);
            SetTextPlaneIndent(window, 0);
            SetTextPlaneIndentEnabled(window, 1);
            SetTextWindowScrollTop(window, 2);
            HomeTextPlaneCursor(window);
            ResetWindowAltColor(window);
            ResetWindowInstantColor(window);
            SaveAndResetTextPlaneAttrs(window);
            SetTextPeriod(window);
            ClearTextPeriod();
            ForgetTextPlaneAttr(window);
            ResetScriptPanels();
            StartScript(s_pendingScene, s_pendingSceneEntry, AllocScriptContext(0, NULL));
            SetTextScrollMode(true);
            SetTextTimedWait(false);
            ClearScriptLongVars();
        case SCRIPT_SCENE_STEP_RUN: {
            i16 result;
            PollScriptPanels();
            result = TickScript(window);
            if (result == SCRIPT_END) {
                NextGameStep();
            } else if (result < 0 && result != SCRIPT_YIELD) {
                if (!StepOnTextPeriod(window)) {
                    PrevGameStep();
                    WaitForScriptText(window);
                }
            }
            break;
        }
        case SCRIPT_SCENE_STEP_END:
            s_messageHookFile = s_messageHookEntry = SCRIPT_MESSAGE_HOOK_NONE;
            SetCurrentScript(FreeScriptContext(GetCurrentScript()));
            TrimScriptFileCache();
            SaveAndResetTextPlaneAttrs(window);
            SetTextWindowScrollTop(window, 0);
            SetTextPlaneIndent(window, 0);
            SetTextPlaneIndentEnabled(window, 0);
            ResetTextPlaneLineStep(window, 3);
            CloseScriptInterface();
            ReturnFromGameState();
            break;
        case SCRIPT_SCENE_STEP_RESUME_FIELD_MAP:
            ExchangeObjectsFrozen(s_objectsWereFrozen);
            ExchangeViewHold(GetGameSub());
            SetGameStep(SCRIPT_SCENE_STEP_RUN);
            ReleaseScriptFiles();
            RestoreScriptState();
            ResetTextPlaneLineStep(window, 2);
            ClearTextPlane(window);
            RepaintTextPlane(window, 3);
            ClearTextPeriod();
            break;
        case SCRIPT_SCENE_STEP_WAIT_PERIOD: {
            i16 top = GetScriptWindowOrDefault(window);
            ScrollTextWindowLine(top);
            SetGameStep(SCRIPT_SCENE_STEP_RUN);
            break;
        }
    }
    return false;
}

// In scrolling mode, schedules a line scroll while the text period has
// not expired. Returns 1 when scheduled.
RVA(0x0003b240, 0x26)
b16 StepOnTextPeriod(i16 window) {
    if (g_textState.scrollEnabled && !TickTextPeriod()) {
        SetGameStep(SCRIPT_SCENE_STEP_WAIT_PERIOD);
        return true;
    }
    return false;
}

RVA(0x0003b270, 0x9f)
void WaitForScriptText(i16 window) {
    i16 top = GetScriptWindowOrDefault(window);
    if (g_textState.timedWait && g_textState.inputWait) {
        if (g_textState.waitFrames > 1) {
            PushWaitState(WAIT_INPUT_OR_FRAMES, WAIT_ON_ANY_INPUT, g_textState.waitFrames - 1, top);
        } else {
            PushWaitState(WAIT_INPUT_OR_FRAMES, WAIT_ON_ANY_INPUT, 1, top);
        }
    } else if (!g_textState.timedWait && g_textState.inputWait) {
        PushWaitState(WAIT_INPUT, WAIT_ON_ANY_INPUT, g_textState.waitFrames, top);
    } else if (g_textState.timedWait && !g_textState.inputWait) {
        if (g_textState.waitFrames > 1) {
            PushWaitState(WAIT_FRAMES, WAIT_ON_ANY_INPUT, g_textState.waitFrames - 1, top);
        }
    }
}

RVA(0x0003b310, 0x2c)
void AdvanceScriptTextWindow(i16 window) {
    i16 top = GetScriptWindowOrDefault(window);
    if (!g_textState.scrollEnabled) {
        ClearMessageWindow(top);
    } else {
        ScrollTextWindowLine(top);
    }
}

RVA(0x0003b340, 0x10f)
void StartActorScene(i16 scene, i16 entry, i16 index, FieldActor* actor) {
    i16 window;
    CloseMessageWindow();
    actor->direction = OppositeDirection(g_party.field.pos.direction);
    RequestFieldRefresh();
    RedrawFieldView();
    PushGameState(GAME_STATE_ACTOR_SCENE);
    window = CreateTextPlane(2, 0);
    SetGamePhase(window);
    RepaintTextPlane(window, 1);
    s_pendingScene = scene;
    s_pendingSceneEntry = entry;
    ResetTextStateDelayed();
    ResetTextPlaneLineStep(window, 2);
    SetTextPlaneIndent(window, 0);
    SetTextPlaneIndentEnabled(window, 0);
    SetTextWindowScrollTop(window, 0);
    ClearTextPlane(window);
    ResetWindowAltColor(window);
    ResetWindowInstantColor(window);
    SaveAndResetTextPlaneAttrs(window);
    SetTextPeriod(window);
    ClearTextPeriod();
    SetTextScrollMode(false);
    ForgetTextPlaneAttr(window);
    ResetScriptPanels();
    StartScript(s_pendingScene, s_pendingSceneEntry, AllocScriptContext(index, actor));
}

RVA(0x0003b450, 0x134)
b16 RunActorScene(void) {
    i16 window = GetGamePhase();
    for (;;) {
        switch (GetGameStep()) {
            case SCRIPT_SCENE_STEP_START:
                NextGameStep();
                NextGameStep();
                ClearFlagBank(EVENT_FLAG_BANK_SCRATCH);
            case SCRIPT_SCENE_STEP_RUN: {
                i16 result;
                PollScriptPanels();
                result = TickScript(window);
                if (result == SCRIPT_END) {
                    NextGameStep();
                } else if (result < 0 && result != SCRIPT_YIELD) {
                    if (!StepOnTextPeriod(window)) {
                        PrevGameStep();
                        WaitForScriptText(window);
                    }
                } else {
                    return UpdateFieldScreen(false);
                }
                break;
            }
            case SCRIPT_SCENE_STEP_ADVANCE_TEXT:
                NextGameStep();
                AdvanceScriptTextWindow(window);
                continue;
            case SCRIPT_SCENE_STEP_WAIT_PERIOD: {
                i16 top = GetScriptWindowOrDefault(window);
                ScrollTextWindowLine(top);
                SetGameStep(SCRIPT_SCENE_STEP_RUN);
                break;
            }
            case SCRIPT_SCENE_STEP_END:
                s_messageHookFile = s_messageHookEntry = SCRIPT_MESSAGE_HOOK_NONE;
                SetCurrentScript(FreeScriptContext(GetCurrentScript()));
                TrimScriptFileCache();
                CloseTextWindow(window);
                CloseScriptInterface();
                ReturnFromGameState();
                break;
        }
        return false;
    }
}

RVA(0x0003b590, 0x48)
void OpSetMessageHook(void) {
    ReadScriptBytePair(&s_messageHookFile, &s_messageHookEntry);
    if (s_messageHookFile == SCRIPT_MESSAGE_HOOK_DISABLE_BYTE
        && s_messageHookEntry == SCRIPT_MESSAGE_HOOK_DISABLE_BYTE) {
        s_messageHookFile = SCRIPT_MESSAGE_HOOK_NONE;
        s_messageHookEntry = SCRIPT_MESSAGE_HOOK_NONE;
        g_textState.messageHookEnabled = false;
    } else {
        g_textState.messageHookEnabled = true;
    }
}

RVA(0x0003b5e0, 0x5f)
void RunMessageHook(void) {
    if (s_messageHookFile != SCRIPT_MESSAGE_HOOK_NONE
        && s_messageHookEntry != SCRIPT_MESSAGE_HOOK_NONE) {
        ScriptContext* saved = GetCurrentScript();
        StartScript(s_messageHookFile, s_messageHookEntry, AllocScriptContext(0, NULL));
        RunCurrentScript();
        FreeScriptContext(GetCurrentScript());
        SetCurrentScript(saved);
    }
}

RVA(0x0003b640, 0xf)
ScriptFileEntry* ScriptFileListTail(ScriptFileEntry* entry) {
    while (true) {
        if (entry->next == NULL) {
            break;
        }
        entry = entry->next;
    }
    return entry;
}

RVA(0x0003b650, 0x61)
ScriptBlock* AppendScriptFileToCache(i16 file) {
    ScriptFileEntry* entry;
    if (!g_scriptFiles) {
        entry = AllocCleared(1, sizeof(ScriptFileEntry));
        g_scriptFiles = entry;
    } else {
        entry = ScriptFileListTail(g_scriptFiles);
        entry->next = AllocCleared(1, sizeof(ScriptFileEntry));
        entry = entry->next;
    }
    entry->block = LoadScriptBlock(NULL, file);
    return entry->block;
}

// Preloads the resident script files.
RVA(0x0003b6c0, 0x5a)
void PreloadScriptFiles(void) {
    u16 file;
    for (file = 0x7f00; file <= 0x7f07; file++) {
        AppendScriptFileToCache(file);
    }
    AppendScriptFileToCache(0xde);
    AppendScriptFileToCache(0xdd);
    AppendScriptFileToCache(0xdc);
    AppendScriptFileToCache(0xdb);
    AppendScriptFileToCache(SCRIPT_CACHE_RESIDENT_TAIL_ID);
}

// The position of `entry` in the cached script file `file`; a zero entry when
// the file is not cached.
RVA(0x0003b720, 0x7a)
ScriptEntry FindCachedScriptEntry(i16 file, i16 entry) {
    ScriptEntry result;
    ScriptFileEntry* cached;
    ClearScriptEntry(&result);
    for (cached = g_scriptFiles; cached != NULL; cached = cached->next) {
        if (GetScriptBlockId(cached->block) == file) {
            return MakeScriptEntry(cached->block, entry);
        }
    }
    return result;
}

RVA(0x0003b7a0, 0x50)
void LoadScriptFileAsCachedId(i16 cacheId, i16 sourceFile) {
    ScriptFileEntry* cached;
    for (cached = g_scriptFiles; cached != NULL; cached = cached->next) {
        if (GetScriptBlockId(cached->block) == cacheId) {
            break;
        }
    }
    if (!cached) {
        AppendScriptFileToCache(sourceFile)->id = cacheId;
        return;
    }
    cached->block = LoadScriptBlock(cached->block, sourceFile);
    cached->block->id = cacheId;
}

RVA(0x0003b7f0, 0x14)
void HoldScriptFiles(void) {
    ScriptFileEntry* entry;
    for (entry = g_scriptFiles; entry != NULL; entry = entry->next) {
        entry->holds++;
    }
}

RVA(0x0003b810, 0x26)
void ReleaseScriptFiles(void) {
    ScriptFileEntry* entry;
    for (entry = g_scriptFiles; entry != NULL; entry = entry->next) {
        if (entry->holds > 0) {
            entry->holds--;
        } else {
            entry->holds = 0;
        }
    }
}

RVA(0x0003b840, 0x71)
void TrimScriptFileCache(void) {
    ScriptFileEntry* entry;
    ScriptFileEntry* next;
    ScriptFileEntry* dead;
    entry = g_scriptFiles;
    if (entry == NULL || entry->block == NULL) {
        return;
    }
    while (GetScriptBlockId(entry->block) != SCRIPT_CACHE_RESIDENT_TAIL_ID) {
        entry = entry->next;
        if (entry == NULL || entry->block == NULL) {
            return;
        }
    }
    while (entry->holds != 0) {
        next = entry->next;
        if (next == NULL) {
            return;
        }
        if (next->holds == 0) {
            break;
        }
        entry = next;
    }
    next = entry->next;
    entry->next = NULL;
    while (next != NULL) {
        dead = next;
        next = next->next;
        FreeScriptBlock(dead->block);
        FreeBlock(dead);
    }
}

// Runs `text` as script code from a scratch block.
RVA(0x0003b8c0, 0x5d)
void RunTextScript(const char* text) {
    char* code;
    if (s_textScript == 0) {
        s_textScript = NewBlockHandle(0x400);
    }
    code = HandleWritePtr(s_textScript);
    strcpy(code, text);
    ScriptJumpTo(s_textScript, 0);
}

RVA(0x0003b920, 0x1e)
void CallTextScript(const char* text) {
    PushCallFrame(g_curScript, 0);
    RunTextScript(text);
}

// Call the full name of a script object as script text: party slot 0, slot 1,
// the party member 0x43bc70 selects, and the script actor.
// @dead-code
// Zero-ref: no rel32 call/jmp, relocated reference or data slot reaches it
// (`giten sema xref --tree`); retail keeps it because the link had no /OPT:REF.
RVA(0x0003b940, 0x18)
void CallFirstMemberName(void) {
    CallTextScript(GetTextToken(TEXT_TOKEN_FULL_NAME, false, SCRIPT_REF_SLOT_BASE));
}

// @dead-code
// Zero-ref: no rel32 call/jmp, relocated reference or data slot reaches it
// (`giten sema xref --tree`); retail keeps it because the link had no /OPT:REF.
RVA(0x0003b960, 0x18)
void CallSecondMemberName(void) {
    CallTextScript(GetTextToken(TEXT_TOKEN_FULL_NAME, false, SCRIPT_REF_SLOT_BASE - 1));
}

// @dead-code
// Zero-ref: no rel32 call/jmp, relocated reference or data slot reaches it
// (`giten sema xref --tree`); retail keeps it because the link had no /OPT:REF.
RVA(0x0003b980, 0x18)
void CallSelectedMemberName(void) {
    CallTextScript(GetTextToken(TEXT_TOKEN_FULL_NAME, false, SCRIPT_REF_FAVOURED_MEMBER));
}

// @dead-code
// Zero-ref: no rel32 call/jmp, relocated reference or data slot reaches it
// (`giten sema xref --tree`); retail keeps it because the link had no /OPT:REF.
RVA(0x0003b9a0, 0x18)
void CallActorName(void) {
    CallTextScript(GetTextToken(TEXT_TOKEN_FULL_NAME, false, SCRIPT_REF_ACTOR));
}

RVA(0x0003b9c0, 0x5e)
void OpPrintRosterName(void) {
    CharacterCore* character = GetRosterCharacter(ReadScriptValue());
    if (character != NULL) {
        FormatFullName(g_scratchBuffer, character);
    } else {
        strcpy(g_scratchBuffer, "NULL PTR");
    }
    CallTextScript(g_scratchBuffer);
}

RVA(0x0003ba20, 0xf)
void OpPrintOperandText(void) {
    CallTextScript(ReadTextToken());
}

RVA(0x0003ba30, 0xaa)
void OpPrintNumber(void) {
    char number[32];
    char* output;
    i16 index;
    g_numberUnit[0] = 0;
    _snprintf(number, sizeof(number), "%ld", ReadScriptValue());
    index = 0;
    output = g_formattedNumber;
    while (number[index]) {
        u16 ch = _mbbtombc((u8)number[index]);
        if (ch > 0xff) {
            *output++ = ch >> 8;
        }
        *output++ = ch;
        index++;
    }
    *output = 0;
    strcat(g_formattedNumber, g_numberUnit);
    CallTextScript(g_formattedNumber);
}

RVA(0x0003bae0, 0x10)
u32 SetTickCounter(u32 value) {
    u32 prev = g_tickCounter;
    g_tickCounter = value;
    return prev;
}

RVA(0x0003baf0, 0x34)
// Turning counting on from off restarts the counter at 0.
GZ_ENUM_RETURN(TickCounterState, i16)
SetTickCountOn(GZ_ENUM_PARAM(TickCounterState, i16) on) {
    GZ_ENUM_LOCAL(TickCounterState, i16) prev = s_tickCountOn;
    if (on == TICK_COUNT_RUNNING && s_tickCountOn == TICK_COUNT_STOPPED) {
        SetTickCounter(0);
    }
    s_tickCountOn = on;
    return prev;
}

RVA(0x0003bb30, 0xb)
void OpStartTickCounter(void) {
    SetTickCountOn(TICK_COUNT_RUNNING);
}

RVA(0x0003bb40, 0xb)
void OpPauseTickCounter(void) {
    SetTickCountOn(TICK_COUNT_PAUSED);
}

RVA(0x0003bb50, 0xb)
void OpStopTickCounter(void) {
    SetTickCountOn(TICK_COUNT_STOPPED);
}

RVA(0x0003bb60, 0x16)
void OpGetTickCounter(void) {
    i16 index = ReadLongVarIndex();
    SetScriptLongVar(index, g_tickCounter);
}

RVA(0x0003bb80, 0x18)
void OpSetTickCounter(void) {
    SetTickCounter(GetScriptLongVar(ReadLongVarIndex()));
}

// Starts the countdown and saves the script file and entry it fires.
RVA(0x0003bba0, 0x1d)
void OpStartCountdown(void) {
    g_countdown = ReadScriptValue();
    ReadScriptBytePair(&s_countdownFile, &s_countdownEntry);
}

RVA(0x0003bbc0, 0x11)
void TickCounter(void) {
    if (s_tickCountOn > TICK_COUNT_STOPPED) {
        g_tickCounter++;
    }
}

RVA(0x0003bbe0, 0x26)
void DrawDownCountdown(u16 amount) {
    if (g_countdown < amount) {
        amount = (u16)g_countdown;
    }
    g_countdown -= amount;
}

// When the countdown has run out, closes the message window and runs the
// saved script entry as a scene (game state 0x15); 1 when it fired.
RVA(0x0003bc10, 0x5e)
b16 FireCountdownEvent(void) {
    if (g_countdown != 0) {
        return false;
    }
    if (!s_countdownFile || !s_countdownEntry) {
        return false;
    }
    CloseMessageWindow();
    PushFieldTextScene(s_countdownFile, s_countdownEntry);
    s_countdownEntry = 0;
    s_countdownFile = 0;
    return true;
}

// The party position of the female human member with the highest
// familiarity (on a tie, the lowest id) who is free to be picked; -1 when
// none.
RVA(0x0003bc70, 0x7b)
i16 FindFavouredMember(void) {
    i16 best = -1;
    u8 bestFamiliarity = 0;
    i16 bestId = -1;
    i16 i;
    CharacterCore* character;
    for (i = 0; i < PARTY_SIZE; i++) {
        character = GetPartyCharacter(i);
        if (character && IsHumanCharacter(character) && character->gender == GENDER_FEMALE
            && !GetPickBlockingCondition(GetCharacterConditions(character))) {
            if (best != -1) {
                if (character->familiarity < bestFamiliarity) {
                    continue;
                }
                if (character->familiarity == bestFamiliarity && character->id > bestId) {
                    continue;
                }
            }
            bestId = character->id;
            bestFamiliarity = character->familiarity;
            best = i;
        }
    }
    return best;
}

// The position of entry `entry` in the entry table that starts a code block.
RVA(0x0003bcf0, 0x17)
i16 GetScriptEntryOffset(u32 code, i16 entry) {
    ScriptCode* data = HandleReadPtr(code);
    return GetScriptRange(data, entry)->offset;
}

RVA(0x0003bd10, 0x26)
ScriptEntry MakeScriptEntry(ScriptBlock* block, i16 entry) {
    ScriptEntry result;
    result.code = block->code;
    result.pc = GetScriptEntryOffset(result.code, entry);
    return result;
}

RVA(0x0003bd40, 0xf4)
void OpPeekPokeScratch(void) {
    u32 value = 0;
    GZ_ENUM_LOCAL(ScriptScratchWidth, i16) width;
    i16 index;
    i16 operation;
    ReadScriptValue();
    ReadScriptValue();
    width = ReadScriptValue();
    index = ReadLongVarIndex();
    operation = ReadScriptValue();
    if (operation == SCRIPT_SCRATCH_PEEK) {
        switch (width) {
            case SCRIPT_SCRATCH_BYTE:
                value = s_scratchValue.value & 0xff;
                break;
            case SCRIPT_SCRATCH_WORD:
                value = s_scratchValue.value & 0xffff;
                break;
            case SCRIPT_SCRATCH_FULL_AT_THREE:
            case SCRIPT_SCRATCH_FULL:
                value = s_scratchValue.value;
                break;
        }
        SetScriptLongVar(index, value);
    } else if (operation == SCRIPT_SCRATCH_POKE) {
        value = GetScriptLongVar(index);
        switch (width) {
            case SCRIPT_SCRATCH_BYTE:
                s_scratchValue.byte = value;
                break;
            case SCRIPT_SCRATCH_WORD:
                s_scratchValue.word = value;
                break;
            case SCRIPT_SCRATCH_FULL_AT_THREE:
            case SCRIPT_SCRATCH_FULL:
                s_scratchValue.value = value;
                break;
        }
    } else {
        SetScriptLongVar(index, g_scriptRegs[operation]);
    }
}

RVA(0x0003be40, 0x29)
i16 AccessScriptReg(i16 write, i16 index, i16 value) {
    if (write) {
        g_scriptRegs[index] = value;
    }
    return g_scriptRegs[index];
}

// Bank 15 flags 0..25 mark which script variables are set.
RVA(0x0003be70, 0x27)
void ClearScriptLongVars(void) {
    i16 i;
    for (i = 0; i < SCRIPT_LONG_VAR_COUNT; i++) {
        g_scriptLongVars[i] = 0;
        ClearEventFlag(EVENT_FLAG_BANK_SYSTEM, i);
    }
}

RVA(0x0003bea0, 0x2a)
void ClearSystemVars(void) {
    i16 i;
    for (i = 0; i < SCRIPT_SYSTEM_VAR_COUNT; i++) {
        g_scriptLongVars[SCRIPT_SYSTEM_VAR_FIRST + i] = 0;
        ClearEventFlag(EVENT_FLAG_BANK_SYSTEM, i + SCRIPT_SYSTEM_VAR_FIRST);
    }
}

RVA(0x0003bed0, 0x29)
void ClearScriptLongVar(i16 index) {
    if (index >= 0 && index < SCRIPT_LONG_VAR_COUNT) {
        g_scriptLongVars[index] = 0;
        ClearEventFlag(EVENT_FLAG_BANK_SYSTEM, index);
    }
}

// The snapshot holds the full bank word; restoration selects system-var marks.
RVA(0x0003bf00, 0x2c)
void SaveSystemVars(u32* vars, u32* systemFlagWord) {
    i16 i;
    i16 var;
    for (i = 0; i < SCRIPT_SYSTEM_VAR_COUNT; i++) {
        var = i + SCRIPT_SYSTEM_VAR_FIRST;
        vars[i] = g_scriptLongVars[var];
    }
    *systemFlagWord = GetSystemFlagWord();
}

RVA(0x0003bf30, 0x2d)
void RestoreSystemVars(u32* vars, u32* systemFlagWord) {
    i16 i;
    for (i = 0; i < SCRIPT_SYSTEM_VAR_COUNT; i++) {
        g_scriptLongVars[SCRIPT_SYSTEM_VAR_FIRST + i] = vars[i];
    }
    RestoreSystemVariableFlags(*systemFlagWord);
}

// Sets a variable and marks it set (in the system bank); returns `value`.
RVA(0x0003bf60, 0x39)
u32 SetScriptLongVar(i16 index, u32 value) {
    if (index == SCRIPT_LONG_VAR_NONE || index < 0 || index >= SCRIPT_LONG_VAR_COUNT) {
        return value;
    }
    g_scriptLongVars[index] = value;
    SetEventFlag(EVENT_FLAG_BANK_SYSTEM, index);
    return value;
}

RVA(0x0003bfa0, 0x1e)
u32 GetScriptLongVar(i16 index) {
    if (index >= 0 && index < SCRIPT_LONG_VAR_COUNT) {
        return g_scriptLongVars[index];
    }
    return 0;
}

// Swaps two variables with their set marks.
// @early-stop register residue: retail keeps `a` in ebx, `b` in edi and the
// swap temporary in esi; the order of the swap, a flag local, `!=`, an early
// return and an i32 temporary are all flat, and the permuter found one island.
RVA(0x0003bfc0, 0x79)
void SwapScriptLongVars(i16 a, i16 b) {
    u32 value;
    i32 changed;
    if (a >= 0 && a < SCRIPT_LONG_VAR_COUNT && b >= 0 && b < SCRIPT_LONG_VAR_COUNT) {
        value = g_scriptLongVars[a];
        g_scriptLongVars[a] = g_scriptLongVars[b];
        g_scriptLongVars[b] = value;
        changed = TestEventFlag(EVENT_FLAG_BANK_SYSTEM, a);
        changed ^= TestEventFlag(EVENT_FLAG_BANK_SYSTEM, b);
        if (changed) {
            ToggleEventFlag(EVENT_FLAG_BANK_SYSTEM, a);
            ToggleEventFlag(EVENT_FLAG_BANK_SYSTEM, b);
        }
    }
}

// Copies a variable and its set mark.
RVA(0x0003c040, 0x59)
void CopyScriptLongVar(i16 dst, i16 src) {
    if (dst >= 0 && dst < SCRIPT_LONG_VAR_COUNT && src >= 0 && src < SCRIPT_LONG_VAR_COUNT) {
        g_scriptLongVars[dst] = g_scriptLongVars[src];
        if (!TestEventFlag(EVENT_FLAG_BANK_SYSTEM, src)) {
            ClearEventFlag(EVENT_FLAG_BANK_SYSTEM, dst);
        } else {
            SetEventFlag(EVENT_FLAG_BANK_SYSTEM, dst);
        }
    }
}

RVA(0x0003c0a0, 0x12)
b16 SetHold(b16 on) {
    b16 prev = s_holdOn;
    s_holdOn = on;
    return prev;
}

// Waits for input or time (the operand selects the kind: 0 and 2 read a
// frame count, 1 waits on input mask 2). While held, runs the wait here until
// it ends and returns 0; otherwise returns -3 to leave the script loop.
RVA(0x0003c0c0, 0x85)
GZ_ENUM_RETURN(ScriptStatus, i16) OpWaitMessage(i16 window) {
    GZ_ENUM_STORAGE(WaitMode, i16) kind;
    u16 mask;
    u16 frames;
    ReadScriptByte();
    kind = ReadScriptByte();
    frames = 0;
    mask = 0xffff;
    switch (kind) {
        case WAIT_INPUT:
            mask = 2;
            break;
        case WAIT_FRAMES:
        case WAIT_INPUT_OR_FRAMES:
            frames = ReadScriptByte();
            break;
    }
    PushWaitState(kind, mask, frames, window);
    if (s_holdOn) {
        while (GetGameState() == GAME_STATE_WAIT) {
            PollIdle(1, 0x18);
            StepWaitState();
        }
        return SCRIPT_CONTINUE;
    }
    return SCRIPT_YIELD;
}

RVA(0x0003c150, 0xf)
void OpPushGameState(void) {
    PushGameState(ReadScriptByte());
}

RVA(0x0003c160, 0x29)
i32 NewCallFrame(void) {
    i32 frame = AllocArrayHandle(1, sizeof(ScriptFrame));
    ScriptFrame* data = HandleWritePtr(frame);
    data->next = 0;
    data->prev = 0;
    return frame;
}

// Frees every frame of a call stack; returns the (empty) stack.
RVA(0x0003c190, 0x42)
i32 FreeCallFrames(i32 stack) {
    i32 frame;
    stack = PopListTail(stack, &frame);
    while (frame != 0) {
        FreeCallFrame(frame);
        stack = PopListTail(stack, &frame);
    }
    return stack;
}

RVA(0x0003c1e0, 0xe)
i32 FreeCallFrame(i32 frame) {
    return FreeHandle(frame);
}

// Saves the return position, the call arguments and the system variables
// (which are then cleared unless `keepVars`), and pushes the frame.
RVA(0x0003c1f0, 0x6a)
i32 PushCallFrame(ScriptContext* script, i16 keepVars) {
    i32 frame = NewCallFrame();
    ScriptFrame* data = HandleWritePtr(frame);
    data->codeBase = script->codeBase;
    data->pc = script->pc;
    data->argA = g_scriptArgA;
    data->argB = g_scriptArgB;
    SaveSystemVars(data->sysVars, &data->systemFlagWord);
    if (!keepVars) {
        ClearSystemVars();
    }
    script->callStack = AppendList(script->callStack, frame);
    return script->callStack;
}

// Pops a frame; unless `discard`, returns to it and restores what it saved.
// With no frame left and not discarding, the script ends.
RVA(0x0003c260, 0x89)
void PopCallFrame(ScriptContext* script, i16 discard) {
    i32 frame;
    ScriptFrame* data;
    script->callStack = PopListTail(script->callStack, &frame);
    if (frame == 0) {
        if (discard == 0) {
            ClearScriptPosition(script);
        }
        return;
    }
    data = HandleReadPtr(frame);
    if (discard == 0) {
        RestoreSystemVars(data->sysVars, &data->systemFlagWord);
        script->codeBase = data->codeBase;
        script->pc = data->pc;
        g_scriptArgA = data->argA;
        g_scriptArgB = data->argB;
    }
    FreeCallFrame(frame);
}

// Discards every call frame of `script`.
RVA(0x0003c2f0, 0x20)
void UnwindCallFrames(ScriptContext* script) {
    while (script->callStack) {
        PopCallFrame(script, 1);
    }
}

// Swaps the two newest call frames.
RVA(0x0003c310, 0x5c)
void SwapTopCallFrames(ScriptContext* script) {
    i32 first;
    i32 second;
    script->callStack = PopListTail(script->callStack, &first);
    if (first != 0) {
        script->callStack = PopListTail(script->callStack, &second);
        script->callStack = AppendList(script->callStack, first);
        if (second != 0) {
            script->callStack = AppendList(script->callStack, second);
        }
    }
}

// Moves the system variables between the running script and a call frame:
// `load` restores them from the frame, otherwise they are saved into it.
RVA(0x0003c370, 0x44)
void TransferFrameVars(i32 frame, i16 load) {
    ScriptFrame* data;
    if (!load) {
        data = HandleWritePtr(frame);
        SaveSystemVars(data->sysVars, &data->systemFlagWord);
    } else {
        data = HandleReadPtr(frame);
        RestoreSystemVars(data->sysVars, &data->systemFlagWord);
    }
}

RVA(0x0003c3c0, 0x11)
i32 TopCallFrame(ScriptContext* script) {
    return GetListTail(script->callStack);
}

// Shows a background picture read from the script (its first two operands;
// two more are read and ignored). Without event flag 9:123 picture 0x31 is
// shown instead; pictures 0x4c and 7 also empty sprite slot 31 or 0.
RVA(0x0003c3e0, 0x6a)
void OpShowBackground(void) {
    i16 image = ReadScriptValue();
    i16 arg = ReadScriptValue();
    ReadScriptValue();
    ReadScriptValue();
    if (!IsEventFlagSet(EVENT_FLAG_BANK_AREA, AREA_FIXED_BACKGROUND)) {
        image = 0x31;
        arg = 4;
    }
    if (image == 0x4c) {
        UnplaceSprite(0x1f);
    } else if (image == 7) {
        UnplaceSprite(0);
    }
    ShowBackground(image, arg);
    RefreshPalette();
    StepBlankRenderMode();
}

RVA(0x0003c450, 0xf)
void OpRestoreBackground(void) {
    RestoreBackground();
    RefreshPalette();
}

RVA(0x0003c460, 0x77)
void OpShowPicture(void) {
    ImageRequest request;
    i16 image = ReadScriptValue();
    i16 variant = ReadScriptValue();
    i16 bitmapSkip = ReadScriptValue();
    ReadScriptValue();
    image += SCENE_PICTURE_FILE_BASE;
    request.file = image;
    request.variant = variant;
    request.flags = 1;
    LoadRequestedScenePicture(request, bitmapSkip);
    if (image != 0x505c) {
        WaitFrames(10);
    }
}

RVA(0x0003c4e0, 0xb7)
void OpShowEventPicture(void) {
    ImageRequest request;
    i16 image = ReadScriptValue();
    i16 variant = ReadScriptValue();
    i16 bitmapSkip = ReadScriptValue();
    ReadScriptValue();
    ReadScriptValue();
    image += SCENE_PICTURE_FILE_BASE;
    request.file = image;
    request.variant = variant;
    request.flags = 1;
    LoadRequestedScenePicture(request, bitmapSkip);
    if ((image > 0x507f && image < 0x5090) || (image > 0x5091 && image < 0x5099)
        || (image > 0x5099 && image < 0x50c8)) {
        WaitFrames(0);
    } else if (image == 0x506e) {
        UnplaceSprite(1);
    }
}

// The script's screen save/restore operand: allocate a new save for bit 0,
// and skip the draw-state pair around either operation for bit 1.
GZ_ENUM_FLAGS_BEGIN(ScriptScreenSaveFlags, i16)
    SCRIPT_SCREEN_SAVE_ALLOCATE = 1,
    SCRIPT_SCREEN_SAVE_SKIP_DRAW_STATE = 2
GZ_ENUM_FLAGS_END(ScriptScreenSaveFlags)

RVA(0x0003c5a0, 0xfd)
void OpSaveRestoreScreen(void) {
    i16 index = ReadLongVarIndex();
    GZ_ENUM_LOCAL(ScriptScreenSaveFlags, i16) flags = ReadScriptValue();
    i16 x = ReadScriptValue();
    i16 y = ReadScriptValue();
    i16 width = ReadScriptValue();
    i16 height = ReadScriptValue();
    i16 state = 0;
    i32 handle;
    ScreenSaveHeader* save;
    if (flags & SCRIPT_SCREEN_SAVE_ALLOCATE) {
        handle = AllocScreenSaveHandle(width, height);
        save = HandleWritePtr(handle);
        if (!(flags & SCRIPT_SCREEN_SAVE_SKIP_DRAW_STATE)) {
            state = SaveDrawState();
        }
        SetScreenSaveOffset(&save->offset, x, y);
        if (!(flags & SCRIPT_SCREEN_SAVE_SKIP_DRAW_STATE)) {
            RestoreDrawState(state);
        }
    } else {
        handle = GetScriptLongVar(index);
        save = HandleWritePtr(handle);
        save->offset = y * SCREEN_SAVE_OFFSET_ROW_STRIDE + x;
        if (!(flags & SCRIPT_SCREEN_SAVE_SKIP_DRAW_STATE)) {
            state = SaveDrawState();
        }
        ApplyTextCursor(save);
        if (!(flags & SCRIPT_SCREEN_SAVE_SKIP_DRAW_STATE)) {
            RestoreDrawState(state);
        }
        handle = FreeHandle(handle);
    }
    SetScriptLongVar(index, handle);
}
