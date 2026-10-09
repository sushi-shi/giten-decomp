#ifndef GITEN_SCRIPT_SCRIPTBLOCK_H
#define GITEN_SCRIPT_SCRIPTBLOCK_H

#include <rva.h>

#include <EnumDomain.h>
#include <Ints.h>

#include <stdio.h>

// The signed ID is mutable: loaders assign disk, cache or layer identities.
// `code` is a memory handle that starts with a 256-entry table of
// {offset, length} words, one per entry point.
typedef struct ScriptBlock {
    i16 id;
    i32 code;
} ScriptBlock;

// The id of a field object's own script block (read from the object script
// file), which FindLayerScriptEntry also takes as that file.
#define SCRIPT_BLOCK_OBJECT 0xff

static __inline i16 GetScriptBlockId(const ScriptBlock* block) {
    return block->id;
}

// A script position: a code block handle and the offset within it.
typedef struct ScriptEntry {
    u32 code;
    i16 pc;
} ScriptEntry;

static __inline void ClearScriptEntry(ScriptEntry* entry) {
    entry->code = 0;
    entry->pc = 0;
}

// Reads a script block from `file` (allocating the block when NULL).
ScriptBlock* ReadScriptBlock(ScriptBlock* block, FILE* file);

// Frees the block and its code; returns NULL.
RVA_DECL(0x0003ad60)
ScriptBlock* FreeScriptBlock(ScriptBlock* block);

// One entry point's code in a block's code handle: its offset from the
// handle start and its length. The 256 ranges come first; the code starts at
// 0x400 (one zero byte per entry in a fresh block).
typedef struct ScriptRange {
    u16 offset;
    u16 length;
} ScriptRange;

#define SCRIPT_ENTRY_COUNT 256

// clang-format off
GZ_ENUM_CONST_BEGIN(ScriptCodeLayout)
    SCRIPT_CODE_TABLE_BYTES = sizeof(ScriptRange) * SCRIPT_ENTRY_COUNT,
    SCRIPT_CODE_INITIAL_BYTES = SCRIPT_CODE_TABLE_BYTES + SCRIPT_ENTRY_COUNT
GZ_ENUM_CONST_END(ScriptCodeLayout);

GZ_ENUM_CONST_BEGIN(ScriptEntryEncoding)
    SCRIPT_ENTRY_CONDITIONAL_LENGTH = 0xffff,
    SCRIPT_ENTRY_HEADER_BYTES = 3,
    SCRIPT_ENTRY_CONDITIONAL_HEADER_BYTES = 7
GZ_ENUM_CONST_END(ScriptEntryEncoding);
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

#endif // GITEN_SCRIPT_SCRIPTBLOCK_H
