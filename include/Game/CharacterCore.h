#ifndef GITEN_GAME_CHARACTERCORE_H
#define GITEN_GAME_CHARACTERCORE_H

#include <rva.h>

#include <EnumDomain.h>
#include <Game/ActionWait.h>
#include <Game/Alignment.h>
#include <Game/Attitude.h>
#include <Game/BattleStat.h>
#include <Game/BloodType.h>
#include <Game/CharacterPools.h>
#include <Game/CharacterStat.h>
#include <Game/Condition.h>
#include <Game/DemonPantheon.h>
#include <Game/EquipPart.h>
#include <Game/GemItemIndex.h>
#include <Game/HumanTitle.h>
#include <Game/ItemId.h>
#include <Game/MapCoord.h>
#include <Game/ObjectRecordId.h>
#include <Game/PickFlags.h>
#include <Game/SavedMapPosition.h>
#include <Ints.h>
#include <Util/CurMax.h>
#include <Util/WordList.h>

#include <string.h>

typedef struct ItemSlot {
    union {
        struct {
            i16 item : 11;
            i16 attachment : 5;
            i16 quantity;
        };
        u32 value;
    };
} ItemSlot;

#define SetItemSlotItem(slot, value)                                                               \
    ((slot)->item = (value), (slot)->attachment = GEM_ITEM_INDEX_NONE)

#define EmptyItemSlot(slot) ((slot)->item = ITEM_ID_EMPTY, (slot)->quantity = 0)

static __inline void ClearItemSlot(ItemSlot* slot) {
    SetItemSlotItem(slot, ITEM_ID_EMPTY);
    slot->quantity = 0;
}

static __inline void EnsurePositiveReturnedItemQuantity(ItemSlot* slot) {
    if (slot->quantity < 1) {
        slot->quantity = 1;
    }
}

typedef struct StatBlock {
    i16 base[11];
    i16 bonus[11];
    i16 modifiers[11];
    i16 equipment[11];
    i16 total[11];
} StatBlock;

typedef enum ActorMode {
    ACTOR_MODE_NONE = 0,
    ACTOR_MODE_ATTACK = 1,
    ACTOR_MODE_FLEE = 2,
    ACTOR_MODE_DEFEND = 3,
    ACTOR_MODE_APPROACH = 4,
    ACTOR_MODE_STEP_INTO_RANGE = 5,
    ACTOR_MODE_STEP_CLOSER = 6,
    ACTOR_MODE_CIRCLE_AROUND = 7,
    ACTOR_MODE_RECOVER = 8,
    ACTOR_MODE_WANDER = 9,
    ACTOR_MODE_IDLE = 10,
    ACTOR_MODE_TALK = 11
} ActorMode;

typedef enum Gender {
    GENDER_NONE = 0,
    GENDER_MALE = 1,
    GENDER_FEMALE = 2
} Gender;

typedef enum PickRole {
    PICK_ROLE_NONE = 0,
    PICK_ROLE_ATTACK = 1,
    PICK_ROLE_GUN = 2,
    PICK_ROLE_COMP = 3,
    PICK_ROLE_MAGIC = 4,
    PICK_ROLE_ITEM = 5,
    PICK_ROLE_EXTRA = 6,
    PICK_ROLE_RETURN = 7,
    PICK_ROLE_DEFENCE = 8
} PickRole;

#define FAMILIARITY_MAX 0x3f
#define HUMAN_ID_LIMIT 32
#define AFFILIATION_COUNT 3
#define AFFILIATION_NONE (-1)

typedef struct CharacterCore {
    i16 id;
    char namePrefix[17];
    char name[17];
    u8 equipmentDetails[7];
    SavedMapPosition returnPosition;
    SavedMapPosition markPosition;
    u8 bloodType;
    u8 sign;
    u8 unknownAfterSign;
    u8 resistance[10];
    i8 affiliation[AFFILIATION_COUNT];
    i16 equipGroup;
    PickFlags pickFlags;
    u32 trainingPoints[4];
    u8 unknownAfterTraining[3];
    u8 dropChance;
    i16 pickItem;
    i16 actionSpeed;
    u16 conditionActionTicks;
    u8 encounterRow;
    i16 shield;
    u8 unknownAfterShield[3];
    u8 pantheon;
    u8 unknownIdentityByte;
    u8 gender;
    u8 level;
    u8 title;
    u8 triggerRange;
    u32 experience;
    i32 macca;
    i32 magnetite;
    i8 alignmentLevelB;
    i8 alignmentLevelA;
    u8 unknownRecordState;
    u8 acting;
    i16 unknownRecordWord;
    CharacterPools pools;
    StatBlock stats;
    i16 battleStats[24];
    i16 battleStatsShown[24];
    ConditionSet conditions;
    ActionWait actionWait;
    i8 pickRole;
    i16 pickTarget : 15;
    i16 pickTargetHigh : 1;
    i16 pickObject : 14;
    i16 pickCostPaid : 1;
    i16 pickNoEffect : 1;
    i8 result : 7;
    u8 resultFlag : 1;
    i32 lastChange;
    i32 selfChange;
    u8 battleTally[15];
    u16 levelBonus;
    u16 hundredths;
    ItemSlot slots[8];
    u8 levelGap;
    u8 familiarity;
    u8 attitude;
    u8 fieldState;
    u8 mode;
    u8 unknownAfterMode;
    u8 personalFlags[32];
    u32 clearedOnLoad[2];
    u8 hpRollBonus;
    WordList skills;
    u8 compState : 3;
    u8 : 5;
    i8 moonRow;
} CharacterCore;

static __inline void SetCharacterPickTarget(CharacterCore* actor, i16 target) {
    actor->pickTarget = target;
    actor->pickTargetHigh = 0;
}

#define GetCharacterEquipment(character) ((character)->slots)

#define GetCharacterAffiliation(character, index) ((character)->affiliation[(index)])
#define SetCharacterAffiliation(character, index, value)                                           \
    ((character)->affiliation[(index)] = (value))

static __inline u8* GetCharacterBattleTallies(CharacterCore* character) {
    return character->battleTally;
}

#define SetCharacterBattleTally(character, index, value)                                           \
    (GetCharacterBattleTallies(character)[(index)] = (value))

#define AbsorbShieldDamage(character, damage)                                                      \
    do {                                                                                           \
        (character)->shield -= (damage);                                                           \
        if ((character)->shield < 0) {                                                             \
            (character)->shield = 0;                                                               \
        }                                                                                          \
    } while (0)

#define SetCharacterPickRole(character, role) ((character)->pickRole = (role))

static __inline b32 IsSkillAction(const CharacterCore* character) {
    return character->pickRole == PICK_ROLE_MAGIC || character->pickRole == PICK_ROLE_EXTRA;
}

#define GetCharacterActionWait(character) (&(character)->actionWait)

#define GetCharacterHpPool(character) (&(character)->pools.hp)

#define GetCharacterMpPool(character) (&(character)->pools.mp)

static __inline ConditionSet* GetCharacterConditions(CharacterCore* character) {
    return &character->conditions;
}

static __inline WordList* GetCharacterSkills(CharacterCore* character) {
    return &character->skills;
}

static __inline u8* GetCharacterFlags(CharacterCore* character) {
    return character->personalFlags;
}

#define TestCharacterFlag(character, index) TestBit(GetCharacterFlags(character), (index))

#define SetCharacterFlag(character, index) SetBit(GetCharacterFlags(character), (index))

#define ClearCharacterFlag(character, index) ClearBit(GetCharacterFlags(character), (index))

#define ChangeCharacterFlag(character, index, op)                                                  \
    ChangeBit(GetCharacterFlags(character), (index), (op))

static __inline void
SetCharacterChanges(CharacterCore* character, i32 targetChange, i32 selfChange) {
    character->lastChange = targetChange;
    character->selfChange = selfChange;
}

#define SetCharacterResult(character, value, flag)                                                 \
    do {                                                                                           \
        (character)->result = (value);                                                             \
        (character)->resultFlag = (flag);                                                          \
    } while (0)

#define IsCharacterHpLow(character) ((character)->pools.hp.cur * 5 < (character)->pools.hp.max)

#define IsHumanCharacter(character) ((character)->id < HUMAN_ID_LIMIT)

static __inline i16 GetAlignmentLevelA(const CharacterCore* character) {
    return character->alignmentLevelA;
}

static __inline i16 GetAlignmentLevelB(const CharacterCore* character) {
    return character->alignmentLevelB;
}

#define GetAlignmentClassA(character) AlignmentClass((character)->alignmentLevelA)
#define GetAlignmentClassB(character) AlignmentClass((character)->alignmentLevelB)

#define GetCharacterExperience(character) ((character)->experience)

#define SetCharacterExperience(character, value) ((character)->experience = (value))

#define GetBattleStatBase(character, stat) ((character)->battleStats[(stat)])

#define GetBattleStatShown(character, stat) ((character)->battleStatsShown[(stat)])

#define SetBattleStatShown(character, stat, value) ((character)->battleStatsShown[(stat)] = (value))

static __inline i16* GetBattleStatGroup(CharacterCore* character, i16 group) {
    return &character->battleStatsShown[group * BATTLE_STATS_PER_GROUP];
}

#define GetTrainingPoints(character, kind) ((character)->trainingPoints[(kind)])

#define ResetBattleStatsToBase(character)                                                          \
    memcpy(                                                                                        \
        (character)->battleStatsShown,                                                             \
        (character)->battleStats,                                                                  \
        sizeof((character)->battleStats)                                                           \
    )

static __inline i16 GetBaseStat(const CharacterCore* character, i16 stat) {
    return character->stats.base[stat];
}

#define SetBaseStat(character, stat, value) ((character)->stats.base[(stat)] = (value))

static __inline i32 GetStatBonus(const CharacterCore* character, i16 stat) {
    return character->stats.bonus[stat] + character->stats.modifiers[stat];
}

#define GetStatEquipment(character, stat) ((character)->stats.equipment[(stat)])

#define GetStatTotal(character, stat) ((character)->stats.total[(stat)])

#define SetStatTotal(character, stat, value) ((character)->stats.total[(stat)] = (value))

static __inline i32 GetSummonMagnetiteCost(const CharacterCore* character) {
    return character->levelBonus * character->level;
}

#endif
