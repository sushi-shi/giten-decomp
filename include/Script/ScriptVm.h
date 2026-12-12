#ifndef GITEN_SCRIPT_SCRIPTVM_H
#define GITEN_SCRIPT_SCRIPTVM_H

#include <EnumDomain.h>
#include <Ints.h>
#include <Script/Opcode.h>
#include <Script/ScriptStatus.h>

extern u16 g_scriptOpcode;

u16 GetScriptOpcode(void);

i16 ExecScriptOpcode(i16 window, u16 op);

#endif
