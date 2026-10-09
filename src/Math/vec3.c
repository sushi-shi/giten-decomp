// @identity-TODO: the owning TU is unproven; this unit holds one contiguous
// retail span until link-order evidence names it.

#include <rva.h>

#include <Math/Vec3.h>
#include <Util/Range.h>

#include <limits.h>

#define PROJECTION_CENTER_X 320
#define PROJECTION_EYE_HEIGHT 233
#define PROJECTION_HORIZON_Y 114
#define FIELD_CELL_SUBSTEP_STRIDE 6
#define FIELD_SUBSTEP_UNITS 75
#define FIELD_CELL_DEPTH_ORIGIN 356
#define FIELD_SUBCELL_AXIS_COUNT 3

RVA(0x0000d3f0, 0x4f)
ScreenPoint ProjectPoint(i16 x, i16 y, i16 z) {
    ScreenPoint point;
    point.x = x * FOCAL_LENGTH / z + PROJECTION_CENTER_X;
    point.y = (PROJECTION_EYE_HEIGHT - y) * FOCAL_LENGTH / z + PROJECTION_HORIZON_Y;
    return point;
}

RVA(0x0000d440, 0x15)
ScreenPoint ProjectFloorPoint(i16 x, i16 z) {
    return ProjectPoint(x, FIELD_MIN_Y, z);
}

// Moves by the 8.8 fixed-point velocity; returns whether any axis moved.
RVA(0x0000d460, 0xa2)
b16 MoveByFixedVelocity(Vec3* pos, const Vec3* velocity) {
    b16 moved = false;
    i16 before;
    before = pos->x;
    pos->x += ClampDelta(before, velocity->x >> FIXED_VELOCITY_FRACTION_BITS, SHRT_MIN, SHRT_MAX);
    if (before != pos->x) {
        moved = true;
    }
    before = pos->y;
    pos->y += ClampDelta(before, velocity->y >> FIXED_VELOCITY_FRACTION_BITS, SHRT_MIN, SHRT_MAX);
    if (before != pos->y) {
        moved = true;
    }
    before = pos->z;
    pos->z += ClampDelta(before, velocity->z >> FIXED_VELOCITY_FRACTION_BITS, SHRT_MIN, SHRT_MAX);
    if (before != pos->z) {
        moved = true;
    }
    return moved;
}

RVA(0x0000d510, 0x65)
void AdvanceFixedVelocityState(FixedVelocityState* state) {
    state->velocity.x += ClampDelta(state->velocity.x, state->delta.x, SHRT_MIN, SHRT_MAX);
    state->velocity.y += ClampDelta(state->velocity.y, state->delta.y, SHRT_MIN, SHRT_MAX);
    state->velocity.z += ClampDelta(state->velocity.z, state->delta.z, SHRT_MIN, SHRT_MAX);
}

// ABI constraint: the in-bounds return retains z, not a Boolean success code.
RVA(0x0000d580, 0x41)
i16 CheckFieldBounds(i16 x, i16 y, i16 z) {
    if (x < FIELD_MIN_X || x > FIELD_MAX_X) {
        return FIELD_OUT_X;
    }
    if (y < FIELD_MIN_Y || y > FIELD_MAX_Y) {
        return FIELD_OUT_Y;
    }
    if (z < FIELD_MIN_Z || z > FIELD_MAX_Z) {
        return FIELD_OUT_Z;
    }
    return z;
}

RVA(0x0000d5d0, 0x1e)
void ClearFixedVelocityState(FixedVelocityState* state) {
    state->delta.x = 0;
    state->velocity.x = 0;
    state->delta.y = 0;
    state->velocity.y = 0;
    state->delta.z = 0;
    state->velocity.z = 0;
}

RVA(0x0000d5f0, 0x53)
void ClampToField(Vec3* pos) {
    pos->x = ClampShort(pos->x, FIELD_MIN_X, FIELD_MAX_X);
    pos->y = ClampShort(pos->y, FIELD_MIN_Y, FIELD_MAX_Y);
    pos->z = ClampShort(pos->z, FIELD_MIN_Z, FIELD_MAX_Z);
}

// Floor position of sub-cell `cell` (3x3) of map cell (column, row).
RVA(0x0000d650, 0x5d)
Vec3* CellToField(i16 column, i16 row, GZ_ENUM_PARAM(FieldSubcell, i16) cell, Vec3* out) {
    out->x =
        (column * FIELD_CELL_SUBSTEP_STRIDE + cell % FIELD_SUBCELL_AXIS_COUNT) * FIELD_SUBSTEP_UNITS
        - FIELD_SUBSTEP_UNITS;
    out->z =
        FIELD_CELL_DEPTH_ORIGIN
        - (row * FIELD_CELL_SUBSTEP_STRIDE + cell / FIELD_SUBCELL_AXIS_COUNT) * FIELD_SUBSTEP_UNITS;
    return out;
}

RVA(0x0000d6b0, 0x4e)
Vec3* UnprojectPoint(i16 x, i16 y, i16 depth, Vec3* out) {
    out->z = depth;
    out->x = UnprojectAxis(x, depth);
    out->y = UnprojectAxis(y, depth);
    return out;
}

RVA(0x0000d700, 0x84)
void RotateOffset(
    i16* x,
    i16* y,
    i16 originX,
    i16 originY,
    GZ_ENUM_PARAM(ViewDirection, i16) facing
) {
    *x -= originX;
    *y -= originY;
    switch (facing) {
        case VIEW_NORTH:
            originX = *x;
            originY = *y;
            break;
        case VIEW_EAST:
            originX = *y;
            originY = -*x;
            break;
        case VIEW_SOUTH:
            originX = -*x;
            originY = -*y;
            break;
        case VIEW_WEST:
            originX = -*y;
            originY = *x;
            break;
    }
    *x = originX;
    *y = originY;
}
