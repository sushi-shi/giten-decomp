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

enum {
    SCRIPT_FADE_MIN_FRAMES_PER_ALPHA_STEP = 1,
    SCRIPT_FADE_CLEAR_FRAMES_PER_ALPHA_STEP = 1
};

#define SCRIPT_MESSAGE_HOOK_NONE (-1)
#define SCRIPT_MESSAGE_HOOK_DISABLE_BYTE 0xff

static i16 s_messageHookFile = SCRIPT_MESSAGE_HOOK_NONE;

static i16 s_messageHookEntry = SCRIPT_MESSAGE_HOOK_NONE;

char g_formattedNumber[64] = {0};

u32 g_scriptLongVars[SCRIPT_LONG_VAR_COUNT] = {0};

static ScriptScratchValue s_scratchValue = {0};

typedef enum ScriptScratchWidth {
    SCRIPT_SCRATCH_BYTE = 1,
    SCRIPT_SCRATCH_WORD = 2,
    SCRIPT_SCRATCH_FULL_AT_THREE = 3,
    SCRIPT_SCRATCH_FULL = 4
} ScriptScratchWidth;

enum {
    SCRIPT_SCRATCH_PEEK = -1,
    SCRIPT_SCRATCH_POKE = -2
};

u32 g_tickCounter = 0;

typedef enum TickCounterState {
    TICK_COUNT_PAUSED = -1,
    TICK_COUNT_STOPPED = 0,
    TICK_COUNT_RUNNING = 1
} TickCounterState;

static i16 s_tickCountOn = TICK_COUNT_STOPPED;

b16 g_inChoices = false;

static i16 s_pendingScene = 0;

static i16 s_pendingSceneEntry = 0;

static ScriptChoice* s_choices = NULL;

static i16 s_choiceIndex = 0;

static i16 s_choiceColumns = 0;

static i16 s_choiceColumnWidth = 0;

static i16 s_choiceTop = 0;

static i16 s_choiceX = 0;

static i16 s_choiceY = 0;

static i16 s_choiceDisabled = 0;

i16 g_windowOption = MOUSE_CANCEL_DISCARD;

static i16 s_objectsWereFrozen = 0;

ScriptFileEntry* g_scriptFiles = NULL;

u32 g_countdown = 0;

static i16 s_countdownFile = 0;

static i16 s_countdownEntry = 0;

static b16 s_holdOn = false;

static i32 s_textScript = 0;

i8 g_shopKind = SPRITE_OVERRIDE_NONE;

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
            DebugTrace(
                "\n\217\211\221\344\202\314\223\271\213\357\211\256\202\305\202\310\202\242\217\352"
                "\215\207\202\315\230A\227\215\202\265\202\304\211\272\202\263\202\242\201BTakubo\n"
            );
        }
    } else if (image == 0x29) {
        if (g_party.field.pos.area == MAP_AREA_HATSUDAI && g_party.field.pos.level == 6
            && g_party.field.pos.x == 8 && g_party.field.pos.y == 2) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y212;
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
            DebugTrace(
                "\n\203R\203\223\203s\203\205\201[\203^"
                "\203V\203\207\203b\203v\202\305\202\310\202\242\217\352\215\207\202\315\230A\227"
                "\215\202\265\202\304\211\272\202\263\202\242\201BTakubo\n"
            );
        } else if (g_party.field.pos.area == MAP_AREA_AMEYA_PLAZA && g_party.field.pos.level == 0
                   && g_party.field.pos.x == 1 && g_party.field.pos.y == 1) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y240;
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
            DebugTrace(
                "\n\227\325\212C\203R\203\215\203V\203A\203\200\202\314\223\271\213\357\211\256\202"
                "\305\202\310\202\242\217\352\215\207\202\315\230A\227\215\202\265\202\304\211\272"
                "\202\263\202\242\201BTakubo\n"
            );
        } else if (g_party.field.pos.area == MAP_AREA_RINKAI_COLISEUM
                   && g_party.field.pos.level == 1 && g_party.field.pos.x == 1
                   && g_party.field.pos.y == 9) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y213;
            DebugTrace(
                "\n\227\325\212C\203R\203\215\203V\203A\203\200\202\314\225\220\212\355\211\256\202"
                "\305\202\310\202\242\217\352\215\207\202\315\230A\227\215\202\265\202\304\211\272"
                "\202\263\202\242\201BTakubo\n"
            );
        } else if (g_party.field.pos.area == MAP_AREA_RINKAI_COLISEUM
                   && g_party.field.pos.level == 1 && g_party.field.pos.x == 6
                   && g_party.field.pos.y == 1) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y225;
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
            DebugTrace(
                "\n\221\345\212\275\212y\212X\202\314\216\360\217\352\202\305\202\310\202\242\217"
                "\352\215\207\202\315\230A\227\215\202\265\202\304\211\272\202\263\202\242\201BTaku"
                "bo\n"
            );
        } else if (g_party.field.pos.area == MAP_AREA_ROPPONGI && g_party.field.pos.level == 0
                   && g_party.field.pos.x == 7 && g_party.field.pos.y == 1) {
            g_shopKind = SPRITE_OVERRIDE_X40_Y225;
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
        DebugTrace(
            "\n\214\344\211\324\211\256\225~"
            "\202\314\203I\203T\203L\214\317\203C\203x\203\223\203g\202\305\202\310\202\242\217\352"
            "\215\207\202\315\230A\227\215\202\265\202\304\211\272\202\263\202\242\201BTakubo\n"
        );
    }

    LoadSpriteImage(slot, image, arg);
    return false;
}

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

b16 OpHideSprite(void) {
    UnplaceSprite(ReadScriptValue());
    return false;
}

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

void OpResetMask(void) {
    ResetMask(ReadScriptValue());
}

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

void OpEnableBackground(void) {
    ShowScenePicture();
    OrSceneFlags(7);
}

void OpSkipValueAndVar(void) {
    ReadScriptValue();
    ReadLongVarIndex();
}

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

void OpPlayAnimation(void) {
    i16 animation = ReadScriptValue();
    i16 x = ReadScriptValue();
    i16 y = ReadScriptValue();
    PushScriptAnimation(animation, x, y);
}

void OpSwapScreenState(void) {
    i16 token = ReadScriptValue();
    i16 index = ReadLongVarIndex();
    i16 previous = SaveScreenState();
    RestoreScreenState(token);
    SetScriptLongVar(index, previous);
}

void SetWindowOption(i16 option) {
    g_windowOption = option;
}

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

b16 OpEndChoices(i16 window) {
    FinishScriptChoice(window);
    PopTextDelay();
    g_inChoices = false;
    return false;
}

b16 OpRunChoiceMenu(i16 window) {
    s_choices = PushScriptChoiceMenu(s_choices, window, 0, g_windowOption);
    return false;
}

void OpGetSelectedObjectId(void) {
    i16 index = ReadLongVarIndex();
    SetScriptLongVar(index, g_selectedObjectId);
}

void OpGetHoveredObjectId(void) {
    i16 index = ReadLongVarIndex();
    SetScriptLongVar(index, g_hoveredObjectId);
}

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

ScriptBlock* LoadScriptBlock(ScriptBlock* block, i16 file) {
    FILE* fp = OpenDataFile(file, DATA_FILE_SCRIPT, 0);
    block = ReadScriptBlock(block, fp);
    block->id = file;
    CloseDataFile(fp);
    return block;
}

ScriptBlock* FreeScriptBlock(ScriptBlock* block) {
    if (!block) {
        return NULL;
    }
    FreeHandle(block->code);
    return FreeBlock(block);
}

void OpScrollWindow(i16 window) {
    i16 lines = ReadScriptValue();
    while (lines) {
        ScrollTextWindowLine(window);
        lines--;
    }
}

void OpGetWindowScrollTop(i16 window) {
    i16 index = ReadLongVarIndex();
    SetScriptLongVar(index, GetTextPlaneHeaderRows(window));
}

void OpSetWindowScrollTop(i16 window) {
    SetTextWindowScrollTop(window, ReadScriptValue());
    SetTextPeriod(window);
}

void OpGetWindowIndent(i16 window) {
    i16 index = ReadLongVarIndex();
    SetScriptLongVar(index, GetTextPlaneIndent(window));
}

void OpSetWindowIndent(i16 window) {
    SetTextPlaneIndent(window, ReadScriptValue());
}

void OpGetWindowScrollStep(i16 window) {
    i16 index = ReadLongVarIndex();
    SetScriptLongVar(index, GetTextPlaneLineStep(window));
}

void OpSetWindowScrollStep(i16 window) {
    ResetTextPlaneLineStep(window, ReadScriptValue());
    SetTextPeriod(window);
}

void OpGetWindowCursor(i16 window) {
    i16 index = ReadLongVarIndex();
    SetScriptLongVar(index, GetTextPlaneCursorX(window));
    index = ReadLongVarIndex();
    SetScriptLongVar(index, GetTextPlaneCursorY(window));
}

void OpSetWindowCursor(i16 window) {
    i16 x = ReadScriptValue();
    SetTextPlaneCursor(window, x, ReadScriptValue());
}

void ThawObjectsForScript(void) {
    s_objectsWereFrozen = ExchangeObjectsFrozen(0);
}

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

b16 StepOnTextPeriod(i16 window) {
    if (g_textState.scrollEnabled && !TickTextPeriod()) {
        SetGameStep(SCRIPT_SCENE_STEP_WAIT_PERIOD);
        return true;
    }
    return false;
}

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

void AdvanceScriptTextWindow(i16 window) {
    i16 top = GetScriptWindowOrDefault(window);
    if (!g_textState.scrollEnabled) {
        ClearMessageWindow(top);
    } else {
        ScrollTextWindowLine(top);
    }
}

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

ScriptFileEntry* ScriptFileListTail(ScriptFileEntry* entry) {
    while (true) {
        if (entry->next == NULL) {
            break;
        }
        entry = entry->next;
    }
    return entry;
}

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

void HoldScriptFiles(void) {
    ScriptFileEntry* entry;
    for (entry = g_scriptFiles; entry != NULL; entry = entry->next) {
        entry->holds++;
    }
}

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

void RunTextScript(const char* text) {
    char* code;
    if (s_textScript == 0) {
        s_textScript = NewBlockHandle(0x400);
    }
    code = HandleWritePtr(s_textScript);
    strcpy(code, text);
    ScriptJumpTo(s_textScript, 0);
}

void CallTextScript(const char* text) {
    PushCallFrame(g_curScript, 0);
    RunTextScript(text);
}

void CallFirstMemberName(void) {
    CallTextScript(GetTextToken(TEXT_TOKEN_FULL_NAME, false, SCRIPT_REF_SLOT_BASE));
}

void CallSecondMemberName(void) {
    CallTextScript(GetTextToken(TEXT_TOKEN_FULL_NAME, false, SCRIPT_REF_SLOT_BASE - 1));
}

void CallSelectedMemberName(void) {
    CallTextScript(GetTextToken(TEXT_TOKEN_FULL_NAME, false, SCRIPT_REF_FAVOURED_MEMBER));
}

void CallActorName(void) {
    CallTextScript(GetTextToken(TEXT_TOKEN_FULL_NAME, false, SCRIPT_REF_ACTOR));
}

void OpPrintRosterName(void) {
    CharacterCore* character = GetRosterCharacter(ReadScriptValue());
    if (character != NULL) {
        FormatFullName(g_scratchBuffer, character);
    } else {
        strcpy(g_scratchBuffer, "NULL PTR");
    }
    CallTextScript(g_scratchBuffer);
}

void OpPrintOperandText(void) {
    CallTextScript(ReadTextToken());
}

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

u32 SetTickCounter(u32 value) {
    u32 prev = g_tickCounter;
    g_tickCounter = value;
    return prev;
}

i16 SetTickCountOn(i16 on) {
    i16 prev = s_tickCountOn;
    if (on == TICK_COUNT_RUNNING && s_tickCountOn == TICK_COUNT_STOPPED) {
        SetTickCounter(0);
    }
    s_tickCountOn = on;
    return prev;
}

void OpStartTickCounter(void) {
    SetTickCountOn(TICK_COUNT_RUNNING);
}

void OpPauseTickCounter(void) {
    SetTickCountOn(TICK_COUNT_PAUSED);
}

void OpStopTickCounter(void) {
    SetTickCountOn(TICK_COUNT_STOPPED);
}

void OpGetTickCounter(void) {
    i16 index = ReadLongVarIndex();
    SetScriptLongVar(index, g_tickCounter);
}

void OpSetTickCounter(void) {
    SetTickCounter(GetScriptLongVar(ReadLongVarIndex()));
}

void OpStartCountdown(void) {
    g_countdown = ReadScriptValue();
    ReadScriptBytePair(&s_countdownFile, &s_countdownEntry);
}

void TickCounter(void) {
    if (s_tickCountOn > TICK_COUNT_STOPPED) {
        g_tickCounter++;
    }
}

void DrawDownCountdown(u16 amount) {
    if (g_countdown < amount) {
        amount = (u16)g_countdown;
    }
    g_countdown -= amount;
}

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

i16 GetScriptEntryOffset(u32 code, i16 entry) {
    ScriptCode* data = HandleReadPtr(code);
    return GetScriptRange(data, entry)->offset;
}

ScriptEntry MakeScriptEntry(ScriptBlock* block, i16 entry) {
    ScriptEntry result;
    result.code = block->code;
    result.pc = GetScriptEntryOffset(result.code, entry);
    return result;
}

void OpPeekPokeScratch(void) {
    u32 value = 0;
    i16 width;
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

i16 AccessScriptReg(i16 write, i16 index, i16 value) {
    if (write) {
        g_scriptRegs[index] = value;
    }
    return g_scriptRegs[index];
}

void ClearScriptLongVars(void) {
    i16 i;
    for (i = 0; i < SCRIPT_LONG_VAR_COUNT; i++) {
        g_scriptLongVars[i] = 0;
        ClearEventFlag(EVENT_FLAG_BANK_SYSTEM, i);
    }
}

void ClearSystemVars(void) {
    i16 i;
    for (i = 0; i < SCRIPT_SYSTEM_VAR_COUNT; i++) {
        g_scriptLongVars[SCRIPT_SYSTEM_VAR_FIRST + i] = 0;
        ClearEventFlag(EVENT_FLAG_BANK_SYSTEM, i + SCRIPT_SYSTEM_VAR_FIRST);
    }
}

void ClearScriptLongVar(i16 index) {
    if (index >= 0 && index < SCRIPT_LONG_VAR_COUNT) {
        g_scriptLongVars[index] = 0;
        ClearEventFlag(EVENT_FLAG_BANK_SYSTEM, index);
    }
}

void SaveSystemVars(u32* vars, u32* systemFlagWord) {
    i16 i;
    i16 var;
    for (i = 0; i < SCRIPT_SYSTEM_VAR_COUNT; i++) {
        var = i + SCRIPT_SYSTEM_VAR_FIRST;
        vars[i] = g_scriptLongVars[var];
    }
    *systemFlagWord = GetSystemFlagWord();
}

void RestoreSystemVars(u32* vars, u32* systemFlagWord) {
    i16 i;
    for (i = 0; i < SCRIPT_SYSTEM_VAR_COUNT; i++) {
        g_scriptLongVars[SCRIPT_SYSTEM_VAR_FIRST + i] = vars[i];
    }
    RestoreSystemVariableFlags(*systemFlagWord);
}

u32 SetScriptLongVar(i16 index, u32 value) {
    if (index == SCRIPT_LONG_VAR_NONE || index < 0 || index >= SCRIPT_LONG_VAR_COUNT) {
        return value;
    }
    g_scriptLongVars[index] = value;
    SetEventFlag(EVENT_FLAG_BANK_SYSTEM, index);
    return value;
}

u32 GetScriptLongVar(i16 index) {
    if (index >= 0 && index < SCRIPT_LONG_VAR_COUNT) {
        return g_scriptLongVars[index];
    }
    return 0;
}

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

b16 SetHold(b16 on) {
    b16 prev = s_holdOn;
    s_holdOn = on;
    return prev;
}

i16 OpWaitMessage(i16 window) {
    i16 kind;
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

void OpPushGameState(void) {
    PushGameState(ReadScriptByte());
}

i32 NewCallFrame(void) {
    i32 frame = AllocArrayHandle(1, sizeof(ScriptFrame));
    ScriptFrame* data = HandleWritePtr(frame);
    data->next = 0;
    data->prev = 0;
    return frame;
}

i32 FreeCallFrames(i32 stack) {
    i32 frame;
    stack = PopListTail(stack, &frame);
    while (frame != 0) {
        FreeCallFrame(frame);
        stack = PopListTail(stack, &frame);
    }
    return stack;
}

i32 FreeCallFrame(i32 frame) {
    return FreeHandle(frame);
}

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

void UnwindCallFrames(ScriptContext* script) {
    while (script->callStack) {
        PopCallFrame(script, 1);
    }
}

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

i32 TopCallFrame(ScriptContext* script) {
    return GetListTail(script->callStack);
}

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

void OpRestoreBackground(void) {
    RestoreBackground();
    RefreshPalette();
}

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

typedef enum ScriptScreenSaveFlags {
    SCRIPT_SCREEN_SAVE_ALLOCATE = 1,
    SCRIPT_SCREEN_SAVE_SKIP_DRAW_STATE = 2
} ScriptScreenSaveFlags;

void OpSaveRestoreScreen(void) {
    i16 index = ReadLongVarIndex();
    i16 flags = ReadScriptValue();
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
