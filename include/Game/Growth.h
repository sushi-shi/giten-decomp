#ifndef GITEN_GAME_GROWTH_H
#define GITEN_GAME_GROWTH_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/BattleStat.h>
#include <Game/Character.h>

void GainLevels(CharacterCore* character, i16 count);

typedef struct LearnableSkillIndex {
    u16 offset;
    i16 character;
} LearnableSkillIndex;

typedef struct LearnableSkillTable {
    i16 count;
    LearnableSkillIndex entries[1];
} LearnableSkillTable;

typedef struct LearnableSkillRequirement {
    i16 skill;
    u16 condition;
} LearnableSkillRequirement;

void LoadLearnableSkillTables(void);
i16 TakeLearnableSkill(CharacterCore* character, i16* skills);

extern const i16 g_affiliationGrowthStats[BATTLE_GROUP_COUNT][2];

#define GetAffiliationGrowthStat(affiliation, choice)                                              \
    (g_affiliationGrowthStats[(affiliation) & (BATTLE_GROUP_COUNT - 1)][choice])

i16 PickGrowthStats(CharacterCore* character, i16* picks, i16 turn);

void DropTopStatPicks(CharacterCore* character, i16* picks);

u32 TrainingThreshold(i16 level);
u32 AddTrainingPointsRaw(CharacterCore* character, i16 kind, u32 amount);
u32 AddTrainingPoints(CharacterCore* character, i16 kind, i16 amount);
i16 ApplyTraining(CharacterCore* character, i16 kind);
void RaiseAffiliationLevels(CharacterCore* character);

void ShowStatPointPrompt(i16 points);

i16 RollWeightedStat(const CharacterCore* character);

i16 CollectLearnableSkills(CharacterCore* character, i16 source);

i16 LearnAllSkills(CharacterCore* character, i16 source);

#endif
