#ifndef GITEN_GAME_SAVEGAME_H
#define GITEN_GAME_SAVEGAME_H

#include <rva.h>

#include <EnumDomain.h>
#include <Enums.h>
#include <Ints.h>

#include <stdio.h>

#define SAVE_TEXT_SIZE 32
#define SAVE_FORMAT_VERSION 4

typedef enum SaveSummaryField {
    SAVE_SUMMARY_NAME = 0,
    SAVE_SUMMARY_LEVEL = 1,
    SAVE_SUMMARY_AREA = 2,
    SAVE_SUMMARY_FLOOR = 3
} SaveSummaryField;

i16 ReadSaveHeader(FILE* fp);
i16 LoadGame(i16 slot, b16 keepField);
i16 SaveGame(i16 slot);
void RecordMarkInLeader(void);
i16 WriteSaveHeader(FILE* fp);
i16 ReadSaveSummary(i16 slot, i16 field);

typedef enum SystemMenuChoiceStep {
    SYSTEM_CHOICE_OPEN = 0,
    SYSTEM_CHOICE_POLL = 1
} SystemMenuChoiceStep;

b16 RunSystemMenu(void);

extern b16 g_loadedBefore;

i16 LoadCharacters(FILE* fp);
i16 LoadFieldState(FILE* fp);
i16 LoadAutomapAreas(FILE* fp);

struct Character;
struct CharacterCore;
i16 LoadCharacter(FILE* fp, struct Character* character);

i16 WriteFieldState(FILE* fp);
i16 WriteCharacter(FILE* fp, struct Character* character);
i16 WriteCharacters(FILE* fp);

i16 WriteAutomapAreas(FILE* fp);

struct Character* FindCharacterById(i16 id);

i16 ComputeActionSpeed(struct CharacterCore* character);

void NormalizeAffiliations(struct CharacterCore* character);

#endif
