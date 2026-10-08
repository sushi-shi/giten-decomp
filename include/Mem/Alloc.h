#ifndef GITEN_MEM_ALLOC_H
#define GITEN_MEM_ALLOC_H

#include <rva.h>

#include <Ints.h>

// @identity-TODO: the owning TU of these platform heap helpers is unproven.

// Native word count/size; a returned allocation is zero-filled.
RVA_DECL(0x00049640)
void* AllocCleared(u16 count, u16 size);

// Native word count and dword size; the byte product remains u32.
RVA_DECL(0x00049680)
void* AllocClearedLong(u16 count, u32 size);

RVA_DECL(0x00049620)
void* ReallocBlock(void* block, u16 size);

// Frees a block (NULL is ignored) and returns NULL.
RVA_DECL(0x000496c0)
void* FreeBlock(void* block);

#endif // GITEN_MEM_ALLOC_H
