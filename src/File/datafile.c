#include <rva.h>

#include <File/DataFile.h>
#include <File/DataFileKind.h>
#include <Game/ObjectRecord.h>
#include <Mem/Alloc.h>
#include <Mem/Handle.h>

static u8 s_cryptKey = 0;

static char s_fileBuffer[0x200] = {0};

static char s_nestedFileBuffer[0x200] = {0};

static FILE* s_dataFile = NULL;

static FILE* s_prevDataFile = NULL;

static i16 s_requestedId = 0;

static i16 s_openedId = 0;

#define DATA_FILE_NO_FALLBACK (-1)

void SetCryptKey(u16 seed) {
    s_cryptKey = seed >> 8;
    s_cryptKey ^= seed;
}

u8 ReadCryptByte(FILE* fp) {
    u8 c;
    u8 cipher;
    fread(&c, 1, 1, fp);
    cipher = c;
    c ^= s_cryptKey;
    s_cryptKey = cipher;
    return c;
}

u16 ReadCryptWord(FILE* fp) {
    u16 low = ReadCryptByte(fp);
    u16 word = ReadCryptByte(fp);
    word <<= 8;
    word |= low;
    return word;
}

u16 ReadCryptBytes(FILE* fp, u16 count, u8* buf) {
    u16 i;
    u8 cipher;
    fread(buf, 1, count, fp);
    for (i = 0; i < count; i++) {
        cipher = buf[i];
        buf[i] ^= s_cryptKey;
        s_cryptKey = cipher;
    }
    return count;
}

void* ReadCryptRecord(FILE* fp, void* out) {
    u16 len;
    fread(&len, 1, 2, fp);
    SetCryptKey(len);
    ReadCryptBytes(fp, len, out);
    return out;
}

i32 ReadCryptHandle(FILE* fp) {
    u16 len;
    i32 handle;
    fread(&len, 1, 2, fp);
    SetCryptKey(len);
    handle = AllocArrayHandle(len, 1);
    ReadCryptBytes(fp, len, HandleWritePtr(handle));
    return handle;
}

void SkipBytes(FILE* fp, u16 count) {
    u8 c;
    for (; count != 0; count--) {
        fread(&c, 1, 1, fp);
    }
}

void SkipRawBlock(FILE* fp) {
    u16 len;
    fread(&len, 1, 2, fp);
    SkipBytes(fp, len);
}

void* ReadRawAlloc(FILE* fp) {
    u16 len;
    void* block;
    fread(&len, 1, 2, fp);
    block = AllocCleared(len, 1);
    fread(block, 1, len, fp);
    return block;
}

i32 ReadRawHandle(FILE* fp) {
    u16 len;
    i32 handle;
    void* data;
    fread(&len, 1, 2, fp);
    handle = AllocArrayHandle(len, 1);
    data = HandleWritePtr(handle);
    fread(data, 1, len, fp);
    return handle;
}

void ReadRawBlock(FILE* fp, void* buf) {
    u16 len;
    fread(&len, 1, 2, fp);
    fread(buf, 1, len, fp);
}

FILE* OpenDataFile(i16 id, i32 kind, i16 variant) {
    char name[64];
    FILE* fp;
    FILE* prev;
    i16 fallback;
    i16 retried;

    s_requestedId = id;
    retried = false;
    sprintf(name, "fc\\fc%.4x.bmp", id);
    fp = fopen(name, "rb");
    for (;;) {
        fallback = DATA_FILE_NO_FALLBACK;
        switch (kind) {
            case DATA_FILE_IMAGE_VARIANT:
                sprintf(name, "fc\\fc%.4x%01d.bin", id, variant);
                fp = fopen(name, "rb");
                if (fp == NULL) {
                    sprintf(name, "fc\\fc%.4x%01d.bin", 0x2262, 0);
                    fp = fopen(name, "rb");
                }
                break;
            case DATA_FILE_IMAGE:
                if (id >= 0x2000 && id <= 0x3fff) {
                    fallback = (id & 0xf) + 0x2000;
                } else if (id >= 0x4000 && id <= 0x4fff) {
                    fallback = 0x4000;
                } else if (id >= 0x5000 && id <= 0x5fff) {
                    fallback = 0x5000;
                } else if (id >= 0x6000 && id <= 0x6fff) {
                    fallback = 0x6050;
                }
                sprintf(name, "fc\\fc%.4x.bin", id);
                fp = fopen(name, "rb");
                if (fp == NULL) {
                    sprintf(name, "fc\\fc%.4x.bin", id & 0xfff0);
                    fp = fopen(name, "rb");
                }
                break;
            case DATA_FILE_IMAGE_FCH:
                sprintf(name, "fc\\fch%.4x.bin", id);
                fp = fopen(name, "rb");
                break;
            case DATA_FILE_EFFECT:
                if (id >= 0x2000 && id <= 0x3fff) {
                    fallback = 0x2000;
                }
                sprintf(name, "et\\ca%.4x.bin", id);
                fp = fopen(name, "rb");
                break;
            case DATA_FILE_MAP:
                fallback = 0;
                sprintf(name, "m\\m%.4x.bin", id);
                fp = fopen(name, "rb");
                break;
            case DATA_FILE_ET_A:
                sprintf(name, "et\\a%.4x.bin", id);
                fp = fopen(name, "rb");
                s_prevDataFile = s_dataFile;
                s_dataFile = fp;
                return fp;
            case DATA_FILE_SOUND_SM:
                fallback = 1;
                sprintf(name, "s\\sm%.3x.bin", id);
                fp = fopen(name, "rb");
                break;
            case DATA_FILE_SOUND_SB:
                fallback = 1;
                sprintf(name, "s\\sb%.3x.bin", id);
                fp = fopen(name, "rb");
                break;
            case DATA_FILE_SOUND_ST:
                sprintf(name, "s\\st%.3x.bin", id);
                fp = fopen(name, "rb");
                break;
            case DATA_FILE_SOUND_SE:
                sprintf(name, "s\\se%.3x.bin", id);
                fp = fopen(name, "rb");
                break;
            case DATA_FILE_SCRIPT:
                if (id >= 0 && id <= 0xdf) {
                    fallback = 1;
                }
                sprintf(name, "m\\ms%.4x.bin", id);
                fp = fopen(name, "rb");
                break;
            case DATA_FILE_OBJECT:
                if (id >= 0x2000 && id <= 0x3fff) {
                    fallback = 0x2020;
                }
                sprintf(name, "p\\p%.4x.bin", id);
                fp = fopen(name, "rb");
                break;
            case DATA_FILE_ITEM_RECORDS:
                sprintf(name, "et\\et%.4x.bin", id);
                fp = fopen(name, "rb");
                break;
            case DATA_FILE_TABLE:
                sprintf(name, "et\\et%.4x.bin", id);
                fp = fopen(name, "rb");
                break;
            case DATA_FILE_GD:
                sprintf(name, "gd%.4x.bin", id);
                fp = fopen(name, "rb");
                break;
            case DATA_FILE_OBJECT_SCRIPT:
                sprintf(name, "et\\id%.4x.bin", id);
                fp = fopen(name, "rb");
                s_prevDataFile = s_dataFile;
                s_dataFile = fp;
                return fp;
        }
        if (fp != NULL || retried == true || fallback == DATA_FILE_NO_FALLBACK) {
            break;
        }
        id = fallback;
        retried = 1;
    }
    prev = s_dataFile;
    s_dataFile = fp;
    s_prevDataFile = prev;
    if (fp != NULL) {
        s_openedId = id;
        if (prev == NULL) {
            setvbuf(fp, s_fileBuffer, _IOFBF, sizeof(s_fileBuffer));
        } else {
            setvbuf(fp, s_nestedFileBuffer, _IOFBF, sizeof(s_nestedFileBuffer));
        }
    }
    return fp;
}

b32 CloseDataFile(FILE* fp) {
    if (fp != NULL) {
        fclose(fp);
    }
    s_dataFile = s_prevDataFile;
    s_prevDataFile = NULL;
    return false;
}

b32 GetLegacyDataFileOpenResult(void) {
    return false;
}

b32 GetLegacyDataFileReadResult(void) {
    return false;
}

b32 GetLegacyDataFileSeekResult(void) {
    return false;
}

b32 GetLegacyDataFileStatus(void) {
    return false;
}

b32 GetLegacyDataFileLength(void) {
    return false;
}

b16 IsLegacyDataFileReady(void) {
    return true;
}
