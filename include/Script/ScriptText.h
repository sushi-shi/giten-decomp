#ifndef GITEN_SCRIPT_SCRIPTTEXT_H
#define GITEN_SCRIPT_SCRIPTTEXT_H

#include <rva.h>

#include <EnumDomain.h>
#include <Ui/MenuBox.h>

typedef struct ScriptWindowNode {
    struct ScriptWindowNode* next;
    struct ScriptWindowNode* prev;
    i16 window;
} ScriptWindowNode;

struct MenuBox;
void RunScriptMenuHandler(struct MenuBox* menu, i16 index, i16 event);

b16 CaptureTextChar(u16 ch);
void SetCapturedText(const char* text);

void CallTextScript(const char* text);

void RunCurrentScript(void);

void SetTextCapture(i16 on);

void ClearTextBuffers(void);

void ClearCapturedText(void);

void OpFormatNumber(void);

void OpFormatCapturedText(void);

i16 StackScriptWindow(i16 window);
void CloseScriptWindows(void);
i16 OpenScriptWindow(u16 kind, i16 arg);
i16 TopScriptWindow(void);

static __inline i16 GetScriptWindowOrDefault(i16 window) {
    i16 top = TopScriptWindow();
    if (top < 0) {
        top = window;
    }
    return top;
}

typedef enum ScriptWindowStackAction {
    SCRIPT_WINDOW_STACK_PUSH_MESSAGE = 0,
    SCRIPT_WINDOW_STACK_DROP_TOP = 1
} ScriptWindowStackAction;

void OpStackMessageWindow(void);
void OpPushScriptWindow(void);
void PopScriptWindow(void);

#endif
