// @identity-TODO: the owning TU is unproven; this unit holds one contiguous
// retail span until link-order evidence names it.

#include <rva.h>

#include <File/DataFile.h>
#include <File/DataFileKind.h>
#include <Game/GameState.h>
#include <Game/StateStack.h>
#include <Gfx/Motion.h>
#include <Gfx/Shot.h>
#include <Math/FieldSubcell.h>

#define SHOT_TARGET_DEPTH_BIAS 2
#define SHOT_SCALED_XZ_NUMERATOR 450
#define SHOT_SCALED_Y_NUMERATOR 373
#define SHOT_SCALED_POSITION_DENOMINATOR 320
#define EFFECT_TABLE_FILE_ID 0x10

DATA(0x00078248)
static ShotFile s_shotData = {0};

DATA(0x00078348)
static Vec3 s_shotPos = {0};

// Velocity (8.8 fixed point) and its per-step change.
DATA(0x00078350)
static FixedVelocityState s_shotVelocity = {0};

DATA(0x00078360)
static Vec3 s_shotStart = {0};

DATA(0x00078368)
static Vec3 s_shotTarget = {0};

DATA(0x00078370)
static ShotTable s_shotTableData = {0};

DATA(0x00078470)
static ShotTable* s_shotTable = NULL;

// Sideways drift per unit of depth travelled.
DATA(0x00078478)
static double s_shotSlope = 0;

DATA(0x00078480)
static i16 s_shotDistanceIndex = 0;

RVA(0x00005480, 0x69)
void LoadShotTable(FILE* fp) {
    u16 i;
    s_shotTable = &s_shotTableData;
    ReadRawBlock(fp, &s_shotData);
    s_shotTable->count = s_shotData.table.count;
    for (i = 0; i < s_shotData.table.count; i++) {
        s_shotTable->kinds[i] =
            (FixedVelocityState*)(s_shotData.bytes + s_shotData.table.offsets[i]);
    }
}

RVA(0x000054f0, 0x127)
i16 SetShotPath(i16 fromX, i16 fromY, i16 toX, i16 toY) {
    MapCoord origin = GetMapCoord();
    i16 depthDistance;
    i16 dx, dz;
    double lateral;
    RotateOffset(&fromX, &fromY, origin.x, origin.y, g_party.field.pos.direction);
    RotateOffset(&toX, &toY, origin.x, origin.y, g_party.field.pos.direction);
    depthDistance = toY - fromY;
    CellToField(fromX, fromY, FIELD_SUBCELL_CENTER, &s_shotStart);
    CellToField(toX, toY, FIELD_SUBCELL_CENTER, &s_shotTarget);
    s_shotStart.z++;
    s_shotTarget.z += SHOT_TARGET_DEPTH_BIAS;
    s_shotStart.z = s_shotStart.z == 0 ? 1 : s_shotStart.z;
    s_shotTarget.z = s_shotTarget.z == 0 ? 1 : s_shotTarget.z;
    dx = s_shotTarget.x - s_shotStart.x;
    dz = s_shotTarget.z - s_shotStart.z;
    lateral = dx;
    if (dz != 0) {
        s_shotSlope = lateral / dz;
    } else {
        s_shotSlope = 0;
    }
    return depthDistance;
}

RVA(0x00005620, 0xb3)
i16 StartShot(i16 kind, i16 depthDistance, i16 height) {
    FixedVelocityState* motions;
    if (depthDistance < 0) {
        depthDistance = -depthDistance;
    }
    motions = GetShotKindMotion(s_shotTable, kind);
    s_shotVelocity = *motions;
    if (depthDistance > 0) {
        s_shotVelocity = GetShotKindMotion(s_shotTable, kind)[depthDistance - 1];
    }
    s_shotPos.x = s_shotStart.x;
    s_shotPos.y = height;
    s_shotPos.z = s_shotStart.z;
    if (s_shotTarget.z <= s_shotStart.z) {
        s_shotVelocity.velocity.z = -s_shotVelocity.velocity.z;
        s_shotVelocity.delta.z = -s_shotVelocity.delta.z;
    }
    return depthDistance;
}

// Codegen constraint: keep the forward-depth edge and the two bounds exits
// separate so the shared arrival block precedes the flying return.
// @early-stop register allocation: retail keeps the saved depth in edi and the
// stepped depth in esi; here the saved depth is extended before the reload,
// so both share esi. Operand order, negation and product spellings are flat.
RVA(0x000056e0, 0xdb)
GZ_ENUM_RETURN(ShotStepResult, i16) StepShot(void) {
    Vec3 before = s_shotPos;
    i16 result;
    MoveByFixedVelocity(&s_shotPos, &s_shotVelocity.velocity);
    AdvanceFixedVelocityState(&s_shotVelocity);
    s_shotPos.x += (i16)((s_shotPos.z - before.z) * s_shotSlope);
    if (s_shotTarget.z - s_shotStart.z > 0) {
        if (s_shotPos.z < s_shotTarget.z) {
            goto moving;
        }
        goto arrived;
    } else if (s_shotPos.z <= s_shotTarget.z) {
        goto arrived;
    }
moving:
    result = CheckFieldBounds(s_shotPos.x, s_shotPos.y, s_shotPos.z);
    if (result == FIELD_OUT_X) {
        return SHOT_STEP_LEFT_FIELD_X;
    }
    if (result == FIELD_OUT_Z) {
        goto arrived;
    }
    if (result == FIELD_OUT_Y) {
    arrived:
        ClampToField(&s_shotPos);
        s_shotPos.y = FIELD_MIN_Y;
        return SHOT_STEP_FINISHED;
    }
    return SHOT_STEP_MOVING;
}

RVA(0x000057c0, 0x40)
Vec3* ShotRelativePoint(i16 x, i16 y, i16 depth, Vec3* out) {
    UnprojectPoint(x, y, depth, out);
    out->x += s_shotPos.x;
    out->y += s_shotPos.y;
    out->z = s_shotPos.z;
    return out;
}

RVA(0x00005800, 0xe)
void StopShot(void) {
    ClearFixedVelocityState(&s_shotVelocity);
}

// @dead-code
// Zero-ref: no rel32 caller, data slot or address-taking (giten sema xref --tree).
RVA(0x00005810, 0x8b)
void GetShotScaledPosition(i16* x, i16* y, i16* z) {
    *x = s_shotPos.x * SHOT_SCALED_XZ_NUMERATOR / SHOT_SCALED_POSITION_DENOMINATOR;
    *y = s_shotPos.y * SHOT_SCALED_Y_NUMERATOR / SHOT_SCALED_POSITION_DENOMINATOR;
    *z = s_shotPos.z * SHOT_SCALED_XZ_NUMERATOR / SHOT_SCALED_POSITION_DENOMINATOR;
    if (*z == 0) {
        *z = 1;
    }
}

RVA(0x000058a0, 0x2a)
void GetShotPosition(i16* x, i16* y, i16* z) {
    *x = s_shotPos.x;
    *y = s_shotPos.y;
    *z = s_shotPos.z;
}

// @dead-code
// Zero-ref: no rel32 caller, data slot or address-taking (giten sema xref --tree).
RVA(0x000058d0, 0x24)
void SetShotPosition(i16 x, i16 y, i16 z) {
    s_shotPos.x = x;
    s_shotPos.y = y;
    s_shotPos.z = z;
}

RVA(0x00005900, 0x12)
void SetShotDistanceIndex(i16 depthDistance) {
    if (depthDistance < 0) {
        depthDistance = -depthDistance;
    }
    s_shotDistanceIndex = depthDistance;
}

RVA(0x00005920, 0x7)
i16 GetShotDistanceIndex(void) {
    return s_shotDistanceIndex;
}

RVA(0x00005930, 0x41)
void LoadEffectTables(void) {
    FILE* fp;
    InitEffectSlots();
    InitEffectImageSets();
    fp = OpenDataFile(EFFECT_TABLE_FILE_ID, DATA_FILE_EFFECT, 0);
    LoadMotionTable(fp);
    LoadShotTable(fp);
    LoadEffectPalettes(fp);
    CloseDataFile(fp);
}

RVA(0x00005980, 0x42)
void LaunchShot(i16 effect, i16 mode, i16 rise, i16 fromX, i16 fromY, i16 toX, i16 toY) {
    i16 depthDistance;
    PushGameState(GAME_STATE_SHOT);
    depthDistance = SetShotPath(fromX, fromY, toX, toY);
    StartEffect(effect, depthDistance);
    SetShotDistanceIndex(depthDistance);
}

RVA(0x000059d0, 0x60)
b16 RunShotState(void) {
    GZ_ENUM_LOCAL(ShotStepResult, i16) result;
    if (GetGamePhase() == 0) {
        ExchangeEffectSkipping(false);
        NextGamePhase();
    }
    result = StepShot();
    if (result == SHOT_STEP_FINISHED) {
        CloseEffect();
        ReturnFromGameState();
        return false;
    }
    StepEffectScript();
    if (GetEffectScript() == NULL || result < 0) {
        ReturnFromGameState();
        StopEffectScript();
        ReleaseEffectPalettes();
    }
    return false;
}

RVA(0x00005a30, 0x50)
b16 RunClosingEffectState(void) {
    if (GetEffectScript() != NULL) {
        ExchangeEffectSkipping(true);
        StepEffectScript();
        if (GetEffectScript() != NULL) {
            return false;
        }
    }
    FreeEffectImageSet(0);
    FreeEffectRecord(0);
    ReturnFromGameState();
    ReleaseEffectPalettes();
    return false;
}
