#ifndef GITEN_GAME_FAMILIARITY_H
#define GITEN_GAME_FAMILIARITY_H

#include <Game/Character.h>
#include <Ints.h>

#include <stdio.h>

void AddFamiliarityCount(i16 id, i16 delta);
void SetLevelGap(CharacterCore* character, i16 gap);
void AddLevelGap(CharacterCore* character, i16 delta);
void SetFamiliarity(CharacterCore* character, i16 familiarity);
void AddFamiliarity(CharacterCore* character, i16 delta);
void SetAnalyzed(i16 id, i16 on);
i32 RollCharacterMagnetite(CharacterCore* character);
i32 RollCharacterMacca(CharacterCore* character);

i16 LoadFamiliarityCounts(FILE* fp);
i16 SaveFamiliarityCounts(FILE* fp);
i16 LoadAnalyzed(FILE* fp);
i16 SaveAnalyzed(FILE* fp);

b16 ClearAnalyzed(void);

#endif
