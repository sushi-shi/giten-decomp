#ifndef GITEN_GAME_CHARACTER_H
#define GITEN_GAME_CHARACTER_H

#include <Game/CharacterCore.h>

typedef struct Character {
    CharacterCore core;
    AlignmentInfo alignmentA;
    AlignmentInfo alignmentB;
    i32 unusedValue;
    u8 unusedBytes[2];
} Character;

static __inline CharacterCore* GetCharacterCore(Character* character) {
    return character ? &character->core : NULL;
}

#define CHARACTER_SLOT_COUNT 16
#define CHARACTER_SLOT_FUSION_RESULT (-1)

extern Character g_characters[CHARACTER_SLOT_COUNT];

Character* GetCharacters(void);
Character* GetCharacter(i16 slot);
i16 GetCharacterId(i16 slot);

void RecalcCharacterStats(CharacterCore* character);

void UnequipPart(i16 slot, i16 part);

void FullyRestoreCharacter(CharacterCore* character);

void InitCharacters(void);
void InitCharacterSlot(i16 slot, i16 id, const char* prefix, const char* name, i16 gender);

Character* CopyCharacterCore(CharacterCore* source, Character* destination);
Character* LoadCharacterCore(i16 id, Character* destination);
i16 FindCharacter(i16 id);

#endif
