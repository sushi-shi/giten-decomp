#ifndef GITEN_SCRIPT_SCRIPTBLOCK_H
#define GITEN_SCRIPT_SCRIPTBLOCK_H

#include <rva.h>

#include <EnumDomain.h>
#include <Ints.h>

#include <stdio.h>

typedef struct ScriptBlock {
    i16 id;
    i32 code;
} ScriptBlock;

#define SCRIPT_BLOCK_OBJECT 0xff

static __inline i16 GetScriptBlockId(const ScriptBlock* block) {
    return block->id;
}

typedef struct ScriptEntry {
    u32 code;
    i16 pc;
} ScriptEntry;

static __inline void ClearScriptEntry(ScriptEntry* entry) {
    entry->code = 0;
    entry->pc = 0;
}

ScriptBlock* ReadScriptBlock(ScriptBlock* block, FILE* file);

ScriptBlock* FreeScriptBlock(ScriptBlock* block);

typedef struct ScriptRange {
    u16 offset;
    u16 length;
} ScriptRange;

#define SCRIPT_ENTRY_COUNT 256

// clang-format off
enum {
    SCRIPT_CODE_TABLE_BYTES = sizeof(ScriptRange) * SCRIPT_ENTRY_COUNT,
    SCRIPT_CODE_INITIAL_BYTES = SCRIPT_CODE_TABLE_BYTES + SCRIPT_ENTRY_COUNT
};

enum {
    SCRIPT_ENTRY_CONDITIONAL_LENGTH = 0xffff,
    SCRIPT_ENTRY_HEADER_BYTES = 3,
    SCRIPT_ENTRY_CONDITIONAL_HEADER_BYTES = 7
};
// clang-format on

typedef struct ScriptCode {
    ScriptRange ranges[SCRIPT_ENTRY_COUNT];
    u8 bytes[1];
} ScriptCode;

static __inline ScriptRange* GetScriptRange(ScriptCode* code, i16 entry) {
    return &code->ranges[entry];
}

ScriptBlock* NewScriptBlock(void);
u16 ReadScriptEntry(ScriptBlock* block, FILE* fp);
u8* ResizeScriptEntry(ScriptBlock* block, i16 entry, i16 length);
void ShiftScriptEntries(ScriptCode* code, i16 entry, i16 delta, u16 size);

ScriptBlock* LoadScriptBlock(ScriptBlock* block, i16 file);
i16 GetScriptEntryOffset(u32 code, i16 entry);
ScriptEntry MakeScriptEntry(ScriptBlock* block, i16 entry);

#endif
