#ifndef GITEN_SCRIPT_BRANCHMODE_H
#define GITEN_SCRIPT_BRANCHMODE_H

#include <EnumDomain.h>

typedef enum ScriptBranchMode {
    SCRIPT_BRANCH_JUMP = 0,
    SCRIPT_BRANCH_CALL = 1
} ScriptBranchMode;

typedef enum ScriptTestPolarity {
    SCRIPT_TEST_NORMAL = 0,
    SCRIPT_TEST_INVERTED = 1
} ScriptTestPolarity;

#endif
