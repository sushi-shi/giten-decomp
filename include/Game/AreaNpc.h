#ifndef GITEN_GAME_AREANPC_H
#define GITEN_GAME_AREANPC_H

#include <EnumDomain.h>
#include <Enums.h>
#include <Game/CellCode.h>
#include <Game/RoomRegion.h>
#include <Gfx/Palette.h>
#include <Ints.h>

typedef enum NpcDirectionMask {
    NPC_DIRECTION_NORTH = 1,
    NPC_DIRECTION_EAST = 2,
    NPC_DIRECTION_SOUTH = 4,
    NPC_DIRECTION_WEST = 8,
    NPC_DIRECTION_ALL = 15
} NpcDirectionMask;

typedef struct AreaNpc {
    u8 pad00[0x14];
    i16 x;
    i16 y;
    i16 directionMask;
    u8 pad1a[4];
    i16 flagBank;
    i16 flagIndex;
    i16 script;
    i16 entry;
    u8 pad26[2];
    i16 textureSlot;
} AreaNpc;

typedef struct NpcTexture {
    u32 other;
    u32 texture;
} NpcTexture;

#define AREA_NPC_COUNT 16
#define AREA_NPC_SLOT_NONE (-1)
#define NPC_TEXTURE_SLOTS 6
#ifdef __cplusplus
extern "C" {
#endif

    extern NpcTexture g_npcTextures[12];

    extern i16 g_viewCellX;
    extern i16 g_viewCellY;

#ifdef __cplusplus
}
#endif

typedef struct SceneScript {
    i16 script;
    i16 entry;
} SceneScript;

struct TreasureBox;

#ifdef __cplusplus
extern "C" {
#endif

    SceneScript BeginBoxScene(struct TreasureBox* box);

    SceneScript GetNpcScript(AreaNpc* npc);

    void FillRegionRect(i16 x0, i16 y0, i16 x1, i16 y1, u8 value);
    void SetRoomRegion(i16 x, i16 y, u8 value);
    void SetGridByte(i32* grid, i16 x, i16 y, u8 value);
    void FillEmptyRegions(i16 width, i16 height, u8 value);
    u8 GetRoomRegion(i16 x, i16 y);
    u8 GetGridByte(i32* grid, i16 x, i16 y);
    b16 IsRegionFlagOn(u8* list, i16 offset);
    void MarkRegionList(u8* list, i16 stride, u8 code, i16 width, i16 height);
    u8* FindRegionData(u8* list, i16 stride, i16 index);
    void SetPrevRegion(i16 x, i16 y, u8 value);
    u8 GetPrevRegion(i16 x, i16 y);
    u8* GetRoomData(i16 code);
    void EnterRoom(i16 code);

#define CELL_OBJECT_INDEX_NONE (-1)
    i16 FindCellObject(i16 id, i16 x, i16 y);
    i16 NextNpcSlot(void);
    void CountPlacedNpc(void);
    i16 GetNpcImageOfCode(i16 code);
    void ClearAreaNpcs(void);
    void AddAreaNpc(const u8* record);
    void MarkAreaNpcs(void);
    void ReleaseNpcTextures(void);
    void LoadNpcTexture(i16 slot, i16 code, i16 mode);
    u16* LoadNpcPalette(u16* colors);
    void LoadAreaNpcImages(u8* record);

#ifdef __cplusplus
}
#endif

// clang-format off
typedef enum FieldEffectCode {
    FIELD_EFFECT_CODE_NONE = 0,
    FIELD_EFFECT_CODE_KNOCK_BACK_TARGET = 1,
    FIELD_EFFECT_CODE_ILLUSION = 3,
    FIELD_EFFECT_CODE_INVISIBLE = 0x11,
    FIELD_EFFECT_CODE_ESTOMA = 0x14,
    FIELD_EFFECT_CODE_TRAESTO = 0x15,
    FIELD_EFFECT_CODE_TRAPORT = 0x16,
    FIELD_EFFECT_CODE_TRAFURI = 0x17,
    FIELD_EFFECT_CODE_SABATOMA = 0x19,
    FIELD_EFFECT_CODE_SPAWN_SECOND_GROUP = 0x1a,
    FIELD_EFFECT_CODE_DESAMAN = 0x1b,
    FIELD_EFFECT_CODE_RAISE_ACCURACY_EVASION = 0x20,
    FIELD_EFFECT_CODE_DOUBLE_MAX_HP_RAISE_WEAPON_STATS = 0x21,
    FIELD_EFFECT_CODE_DOUBLE_MAX_POOLS_THEN_ASH = 0x22,
    FIELD_EFFECT_CODE_SUCCEED_WITHOUT_ACTION = 0x23
} FieldEffectCode;
// clang-format on

typedef enum FieldEffectResult {
    FIELD_EFFECT_FAILED = -1,
    FIELD_EFFECT_NONE = 0,
    FIELD_EFFECT_DONE = 1
} FieldEffectResult;

#ifdef __cplusplus
extern "C" {
#endif

    i16 RunFieldEffect(i16 effect);
    i16 KnockBack(i16 who);
    i16 ShieldTarget(void);
    i16 SetTargetFlag21(void);
    b16 ScatterObjects(void);
    b16 RequestReturnToLeaderPoint(void);
    b16 RequestReturnToLeaderMark(void);
    i16 KnockBackActor(void);
    i16 SpawnActorGroup(void);
    i16 SealTarget(void);
    i16 RaiseTargetFlag23(void);
    i16 RaiseTargetFlag25(void);
    i16 RaiseTargetFlag26(void);

    void DrawAreaNpcs(void);
    u32 GetNpcTexture(i16 slot);
    u32 DrawNpcAt(i16 x, i16 y, i16 depth, AreaNpc* npc, i16 index);

#ifdef __cplusplus
}
#endif

#endif
