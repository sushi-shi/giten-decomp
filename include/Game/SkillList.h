#ifndef GITEN_GAME_SKILLLIST_H
#define GITEN_GAME_SKILLLIST_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/CharacterCore.h>
#include <Util/WordList.h>

#define SKILL_LIST_END (-1)

i16* GetLearnableSkillList(i16 id, i16 source);

typedef struct SkillRank {
    i16 skill;
    i16 level;
} SkillRank;

typedef struct SkillRankList {
    i16 count;
    SkillRank entries[1];
} SkillRankList;

static __inline SkillRank* GetSkillRank(SkillRankList* list, i16 index) {
    return &list->entries[index];
}

i32 BuildLearnableSkillRanks(CharacterCore* character);
int CompareSkillRanks(const void* left, const void* right);

b16 RollSkillLearning(const CharacterCore* character, i16 skill);

enum {
    ROSTER_SKILL_PREFIX_COUNT = 6
};

i16 AppendUniqueSkill(WordList* list, i16 skill);
i16 TrimSkillListPrefix(WordList* list);

void CopySkillList(CharacterCore* from, WordList* to);

#define SKILL_LIST_CAPACITY 30

static __inline b32 IsSkillListFull(const WordList* list) {
    return GetWordCount(list) >= SKILL_LIST_CAPACITY;
}

i16 LearnLevelSkill(CharacterCore* character);

i16 RemoveLowestAffiliatedSkill(CharacterCore* character);

i16 FindSkillAffiliation(const CharacterCore* character, i16 skill);

i16 HighestAffiliatedSkillLevel(CharacterCore* character);

#endif
