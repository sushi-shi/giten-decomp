#ifndef GITEN_GAME_SKILL_H
#define GITEN_GAME_SKILL_H

#include <rva.h>

#include <EnumDomain.h>
#include <Enums.h>
#include <Game/AttackAttribute.h>
#include <Game/AttackMode.h>
#include <Game/SkillFamily.h>
#include <Game/SkillMessage.h>
#include <Game/TargetArea.h>
#include <Game/TargetFlags.h>
#include <Ints.h>

// clang-format off
typedef enum SkillUseModes {
    SKILL_USE_FIELD = 1,
    SKILL_USE_WORLD_MAP = 2,
    SKILL_USE_FIELD_BATTLE = 4
} SkillUseModes;
// clang-format on

// clang-format off
typedef enum SkillUseModeResult {
    SKILL_USE_MODE_FORBIDDEN = -1,
    SKILL_USE_MODE_ALLOWED = 1
} SkillUseModeResult;
// clang-format on

// clang-format off
typedef enum SkillAreaAvailability {
    SKILL_AREA_FORBIDDEN = -1,
    SKILL_AREA_FIELD_MARKED = 0,
    SKILL_AREA_ALLOWED = 1
} SkillAreaAvailability;
// clang-format on

// clang-format off
typedef enum SkillAvailability {
    SKILL_AVAILABILITY_FORBIDDEN = -1,
    SKILL_AVAILABILITY_BLOCKED = 0,
    SKILL_AVAILABILITY_ALLOWED = 1
} SkillAvailability;
// clang-format on

// clang-format off
typedef enum SkillKind {
    SKILL_KIND_BASE_ATTACK = 0,
    SKILL_KIND_ATTACK = 1,
    SKILL_KIND_RESTORE = 2,
    SKILL_KIND_BATTLE_TALLY = 3,
    SKILL_KIND_BATTLE_STAT = 4,
    SKILL_KIND_HP_DRAIN = 5,
    SKILL_KIND_MP_DAMAGE = 6,
    SKILL_KIND_MP_DRAIN = 7,
    SKILL_KIND_EXPERIENCE_DRAIN = 8,
    SKILL_KIND_CLEAR_BATTLE_TALLIES = 9,
    SKILL_KIND_CLEAR_BATTLE_TALLIES_ALIAS = 10,
    SKILL_KIND_RESET_BATTLE_STATS = 11,
    SKILL_KIND_FIELD_TRAVEL = 12,
    SKILL_KIND_SUMMON = 13,
    SKILL_KIND_FIELD_EFFECT_REPORT_SUCCESS = 14,
    SKILL_KIND_FIELD_EFFECT = 15,
    SKILL_KIND_INERT = 16
} SkillKind;
// clang-format on

#define SKILL_KIND_BITS 6
#define SKILL_MODE_BITS 2
typedef struct SkillParameters {
    union {
        struct {
            u8 kind : SKILL_KIND_BITS;
            u8 mode : SKILL_MODE_BITS;
        };
        u8 type;
    };
    u8 family;
    u8 level;
    i8 cost;
    u8 usable;
    u8 targetArea;
    u8 targetFlags;
    u8 targetCounts;
    u8 attackRange;
    u8 valueA;
    u8 valueB;
    u8 wear;
    u8 attackAttribute;
    u8 inflictedCondition;
    u8 effectCode;
    u8 effect;
    SkillMessage beforeMessage;
} SkillParameters;

#define SKILL_COST_WHOLE_MP 0x7f
#define SKILL_COST_WHOLE_HP 0x80

#define GetSkillParameterCost(parameters) ((parameters)->cost)

#define SkillCostsFullPool(parameters)                                                             \
    (GetSkillParameterCost(parameters) == -SKILL_COST_WHOLE_HP                                     \
     || GetSkillParameterCost(parameters) == SKILL_COST_WHOLE_MP)

typedef struct SkillHeader {
    SkillParameters parameters;
    SkillMessage afterMessage;
} SkillHeader;

static __inline void* GetSkillRecordText(SkillHeader* record) {
    return record + 1;
}

typedef struct SkillView {
    SkillParameters parameters;
    char* name;
    char* description;
} SkillView;

typedef struct SkillTable {
    i16 count;
    u16 offsets[1];
} SkillTable;

SkillHeader* GetSkillTableHeader(i16 id);
char* GetSkillName(i16 id);
char* GetSkillDescription(i16 id);
SkillHeader* GetSkillHeader(i16 id);

static __inline u8 GetSkillTargetFlags(i16 id) {
    return GetSkillHeader(id)->parameters.targetFlags;
}

#define GetSkillShotId(id) (GetSkillHeader(id)->parameters.effect)

#define GetSkillValueA(record) ((record)->parameters.valueA)

#define GetSkillValueB(record) ((record)->parameters.valueB)

static __inline u8 GetSkillAttackAttribute(SkillHeader* record) {
    return record->parameters.attackAttribute;
}

static __inline i16 GetSkillEffectCode(SkillHeader* record) {
    return record->parameters.effectCode;
}

static __inline u8 GetSkillInflictedCondition(SkillHeader* record) {
    return record->parameters.inflictedCondition;
}

#define GetSkillUseModes(record) ((record)->parameters.usable)

#define GetSkillAttackRange(id) (GetSkillHeader(id)->parameters.attackRange)

SkillMessage* GetSkillMessage(i16 id, b16 after);
i16 GetSkillCost(i16 id);
i16 GetSkillCount(void);
SkillHeader* CopySkillHeader(i16 id, SkillHeader* dst);
void CacheSkill(i16 id, i16 value);
i32 WearSkillValue(i16 value);
void ResetRecordCache(void);
i16 GetRecordValue(void);
i16 GetSkillCostMargin(i16 cost, struct CharacterCore* character);
SkillView* GetSkillView(i16 id);
void LoadSkillTables(void);
i16 CheckSkillArea(i16 id);
i16 CheckSkillAvailability(i16 id, struct CharacterCore* character);
i32 GetSkillKind(i16 id);
u16 GetSkillMode(i16 id);
u16 GetSkillFamily(i16 id);
u16 GetSkillLevel(i16 id);
i16 FindSkill(i16 start, u16 familyA, u16 familyB, u16 familyC, i16 maxLevel);

void ApplySkillEffect(i16 skill, struct CharacterCore* user, struct CharacterCore* target);

void AdvanceCachedSkillWear(void);

i16 CheckSkillUseModes(u16 usable);

#endif
