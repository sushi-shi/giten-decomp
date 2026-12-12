#ifndef GITEN_SCRIPT_SCRIPTSTATUS_H
#define GITEN_SCRIPT_SCRIPTSTATUS_H

#include <EnumDomain.h>

typedef enum ScriptStatus {
    SCRIPT_YIELD = -3,
    SCRIPT_DEFERRED_CHAR = -2,
    SCRIPT_END = -1,
    SCRIPT_CONTINUE = 0
} ScriptStatus;

#endif
