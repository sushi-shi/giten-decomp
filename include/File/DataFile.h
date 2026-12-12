#ifndef GITEN_FILE_DATAFILE_H
#define GITEN_FILE_DATAFILE_H

#include <rva.h>

#include <Ints.h>

#include <stdio.h>

void SetCryptKey(u16 seed);
u8 ReadCryptByte(FILE* fp);
u16 ReadCryptBytes(FILE* fp, u16 count, u8* buf);
void* ReadCryptRecord(FILE* fp, void* out);
void SkipBytes(FILE* fp, u16 count);
void ReadRawBlock(FILE* fp, void* buf);
FILE* OpenDataFile(i16 id, i32 kind, i16 variant);
b32 CloseDataFile(FILE* fp);

u16 ReadCryptWord(FILE* fp);

void* ReadCryptRecord(FILE* fp, void* out);

i32 ReadCryptHandle(FILE* fp);

void SkipRawBlock(FILE* fp);

i32 ReadRawHandle(FILE* fp);

void* ReadRawAlloc(FILE* fp);

#endif
