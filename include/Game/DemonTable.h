#ifndef GITEN_GAME_DEMONTABLE_H
#define GITEN_GAME_DEMONTABLE_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/DemonClass.h>
#include <Game/DemonPantheon.h>
#include <Game/DemonRace.h>
#include <Game/HumanTitle.h>
#include <Ints.h>

typedef enum DemonTableFlags {
    DEMON_FLAG_LOW_VALUE = 0x01,
    DEMON_FLAG_LOW_UNAVAILABLE = 0x04,
    DEMON_FLAG_HIGH_VALUE = 0x10,
    DEMON_FLAG_HIGH_UNAVAILABLE = 0x40
} DemonTableFlags;

#define DEMON_FLAG_HIGH_SHIFT 4

typedef enum FusionFlagValue {
    FUSION_FLAG_UNAVAILABLE = -1,
    FUSION_FLAG_CLEAR = 0,
    FUSION_FLAG_SET = 1
} FusionFlagValue;

typedef struct DemonTableEntry {
    u8 race;
    u8 pantheon;
    u8 level;
    u8 flags;
} DemonTableEntry;

typedef struct DemonTable {
    i16 count;
    DemonTableEntry entries[];
} DemonTable;

typedef struct DemonNameTable {
    u16 count;
    u16 offsets[];
} DemonNameTable;

void LoadDemonTables(void);
i16 GetDemonRace(i16 id);
i16 GetDemonPantheon(i16 id);
i16 GetDemonLevel(i16 id);
i16 GetDemonFlagLow(i16 id);
i16 GetDemonFlagHigh(i16 id);
i16 GetDemonCount(void);
i16 GetRaceClass(i16 race);
i16 GetDemonClass(i16 id);

char* GetDemonRaceName(i16 id);
char* GetDemonClassName(i16 id);
char* GetDemonPantheonName(i16 id);
char* GetHumanTitleName(i16 index);
char* CopyObjectRecordName(i16 id, char* destination);

i16 FindStrongestOfRace(i16 maxLevel, i16 race);
i16 FindDemonOfRace(i16 maxLevel, i16 race);
i16 FindStrongestOfClass(i16 maxLevel, i16 cls);
i16 FindNextOfRace(i16 id, i16 wrap);
i16 ScaleLevelGap(i16 a, i16 b);

#endif
