#ifndef GITEN_MATH_VEC3_H
#define GITEN_MATH_VEC3_H

#include <EnumDomain.h>
#include <Game/ViewDirection.h>
#include <Ints.h>
#include <Math/Coord.h>
#include <Math/FieldSubcell.h>

typedef struct Vec3 {
    i16 x;
    i16 y;
    i16 z;
} Vec3;

typedef struct FixedVelocityState {
    Vec3 velocity;
    Vec3 delta;
} FixedVelocityState;

typedef Coord ScreenPoint;

#define FIELD_MIN_X -2475
#define FIELD_MAX_X 2475
#define FIELD_MIN_Y 0
#define FIELD_MAX_Y 373
#define FIELD_MIN_Z 281
#define FIELD_MAX_Z 2306
// clang-format off
typedef enum FieldBoundsFailure {
    FIELD_OUT_X = -1,
    FIELD_OUT_Y = -2,
    FIELD_OUT_Z = -3
} FieldBoundsFailure;
// clang-format on

#define FOCAL_LENGTH 281
#define FIXED_VELOCITY_FRACTION_BITS 8

static __inline i16 UnprojectAxis(i16 value, i16 depth) {
    return value * depth / FOCAL_LENGTH;
}

ScreenPoint ProjectPoint(i16 x, i16 y, i16 z);
ScreenPoint ProjectFloorPoint(i16 x, i16 z);
b16 MoveByFixedVelocity(Vec3* pos, const Vec3* velocity);
void AdvanceFixedVelocityState(FixedVelocityState* state);
i16 CheckFieldBounds(i16 x, i16 y, i16 z);
void ClearFixedVelocityState(FixedVelocityState* state);
void ClampToField(Vec3* pos);
Vec3* CellToField(i16 column, i16 row, i16 cell, Vec3* out);
Vec3* UnprojectPoint(i16 x, i16 y, i16 depth, Vec3* out);
void RotateOffset(i16* x, i16* y, i16 originX, i16 originY, i16 facing);

#endif
