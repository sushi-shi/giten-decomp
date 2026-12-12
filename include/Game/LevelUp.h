#ifndef GITEN_GAME_LEVELUP_H
#define GITEN_GAME_LEVELUP_H

void LevelUpNop(void);

#include <rva.h>

#include <EnumDomain.h>
#include <Enums.h>
#include <Game/CharacterStat.h>
#include <Ints.h>
#include <Ui/Message.h>

extern i32 g_rewardExperience;

extern i32 g_rewardMagnetite;

struct CharacterCore;

u32 ExperienceForLevel(i16 level, i16 id);
i32 ExperienceToLevel(i16 level, u32 experience, i16 id);
i32 AddExperience(struct CharacterCore* character, i32 amount);
i32 ShareExperience(i32 amount);
void RaiseExperienceToLevel(struct CharacterCore* character);

i16 CountPendingLevels(i16 slot);
i16 CountPartyPendingLevels(void);
i16 FindLevelUpSlot(void);

b16 ApplyLevelStatGrowth(struct CharacterCore* character);
i16 GetStatRaiseClampDelta(const struct CharacterCore* character, i16 stat);
i16 CountRaisableStats(const struct CharacterCore* character);
#define RAISABLE_STAT_NONE (-1)
i16 ResolveRaisableStat(const struct CharacterCore* character, i16 stat);

typedef enum RewardClickResult {
    REWARD_CLICK_NONE = -1,
    REWARD_CLICK_CONFIRM = 0,
    REWARD_CLICK_RIGHT_BUTTON = 2
} RewardClickResult;

i16 PollRewardClick(i16 inputA, i16 inputB, i16 inputC, i16* x, i16* y);
i16 GrantBattleRewards(void);
void MarkRewardsPending(void);

char* FormatLevelUpMessage(char* buf, i16 slot);

#define ShowPendingLevelUpMessage(buffer)                                                          \
    do {                                                                                           \
        MarkRewardsPending();                                                                      \
        FormatLevelUpMessage((buffer), FindLevelUpSlot());                                         \
        ShowMessage((buffer), 0x3c);                                                               \
    } while (0)

typedef enum LevelUpPhase {
    LEVEL_UP_PHASE_OPEN = 0,
    LEVEL_UP_PHASE_CLOSE = 1,
    LEVEL_UP_PHASE_PICK_MEMBER = 2,
    LEVEL_UP_PHASE_SKIP = 3,
    LEVEL_UP_PHASE_DISTRIBUTE = 4,
    LEVEL_UP_PHASE_DISTRIBUTE_DEMON = 5,
    LEVEL_UP_PHASE_REDRAW_STAT = 6
} LevelUpPhase;

typedef enum LevelUpCloseStep {
    LEVEL_UP_CLOSE_FADE = 0,
    LEVEL_UP_CLOSE_RESTORE = 1
} LevelUpCloseStep;

typedef enum LevelUpHumanStep {
    LEVEL_UP_HUMAN_COUNT_LEVELS = 0,
    LEVEL_UP_HUMAN_PICK_GROWTH = 1,
    LEVEL_UP_HUMAN_APPLY_GROWTH = 2,
    LEVEL_UP_HUMAN_OPEN_POINT_PICKER = 3,
    LEVEL_UP_HUMAN_DISTRIBUTE_POINTS = 4,
    LEVEL_UP_HUMAN_FINISH_LEVELS = 5,
    LEVEL_UP_HUMAN_LEARN_SKILL = 6
} LevelUpHumanStep;

typedef enum LevelUpDemonStep {
    LEVEL_UP_DEMON_CHECK_PENDING = 0,
    LEVEL_UP_DEMON_APPLY_GROWTH = 1,
    LEVEL_UP_DEMON_FINISH_LEVEL = 2
} LevelUpDemonStep;

typedef enum LevelUpRedrawStep {
    LEVEL_UP_REDRAW_RAISED = 0,
    LEVEL_UP_REDRAW_NORMAL = 1,
    LEVEL_UP_REDRAW_RETURN = 2
} LevelUpRedrawStep;

b16 RunLevelUp(void);

#endif
