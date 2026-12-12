#include <rva.h>

#include <Game/AreaMap.h>
#include <Game/FieldHud.h>
#include <Game/FieldSight.h>
#include <Game/FieldView.h>
#include <Game/MapCoord.h>
#include <Game/TreasureBox.h>
#include <Game/ViewCellAxis.h>
#include <Game/WorldMap.h>
#include <Gfx/ScreenDimensions.h>
#include <Input/Mouse.h>
#include <Platform/PlatformApi.h>
#include <Util/BitMask.h>
#include <Util/List.h>
#include <Util/Range.h>
#include <Util/Text.h>

#include <limits.h>
#include <math.h>
#include <mbstring.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

typedef struct ViewCell {
    i16 col;
    i16 row;
} ViewCell;

static i16 s_viewFloodMask[4][7] = {
    {1, 1, 1, 1, 1, 1, 1},
    {0, 1, 1, 1, 1, 1, 0},
    {0, 0, 1, 1, 1, 0, 0},
    {0, 0, 0, 1, 0, 0, 0},
};

static i16 s_unusedViewCellLists[7][4] = {
    {0, 0, 0, 0},
    {1, 0, 0, 0},
    {2, 9, 12, 0},
    {2, 3, 4, 9},
    {5, 10, 11, 0},
    {5, 6, 7, 10},
    {8, 0, 0, 0},
};

static i16 s_viewCellNumbers[4][7] = {
    {1, 2, 3, 4, 5, 6, 7},
    {0, 8, 9, 10, 11, 12, 0},
    {0, 0, 13, 14, 15, 0, 0},
    {0, 0, 0, 16, 0, 0, 0},
};

static ViewCell s_viewCellOrder[17] = {
    {0, 0},
    {1, 0},
    {2, 0},
    {3, 0},
    {4, 0},
    {5, 0},
    {6, 0},
    {1, 1},
    {2, 1},
    {3, 1},
    {4, 1},
    {5, 1},
    {2, 2},
    {3, 2},
    {4, 2},
    {3, 3},
};

static u8 s_drawTable[0x200];

i16 g_viewCells[4][7] = {0};

char g_filteredText[256] = {0};

i32 PowerOfTwo(i16 exponent) {
    i32 value = 1;
    i16 i;
    for (i = 0; i < exponent; i++) {
        value <<= 1;
    }
    return value;
}

u8* OffsetByWord(u8* base, const u16* offset) {
    return base + *offset;
}

void* OffsetBy(void* base, u16 offset) {
    u8* bytes = base;
    return bytes + offset;
}

i32 ClampInt(i32 value, i32 lo, i32 hi) {
    if (value < lo) {
        value = lo;
    } else if (value > hi) {
        value = hi;
    }
    return value;
}

i16 ClampShort(i16 value, i16 lo, i16 hi) {
    if (value < lo) {
        value = lo;
    } else if (value > hi) {
        value = hi;
    }
    return value;
}

u16 ClampUShort(u16 value, u16 lo, u16 hi) {
    if (value < lo) {
        value = lo;
    } else if (value > hi) {
        value = hi;
    }
    return value;
}

i16 ClampToShort(i32 value) {
    return ClampInt(value, SHRT_MIN, SHRT_MAX);
}

u16 ClampToUShort(i32 value) {
    return ClampInt(value, 0, USHRT_MAX);
}

i32 RoundToInt(double value) {
    if (value < 0.0) {
        return -(i32)(fabs(value) + 0.5);
    }
    return (i32)(value + 0.5);
}

i16 RoundToShort(double value) {
    return ClampToShort(RoundToInt(value));
}

i16 RandomUpTo(u8 range) {
    return rand() % (range + 1);
}

i16 RandomAverage(i16 lo, i16 hi, i16 samples) {
    i16 range = hi - lo;
    i16 sum = 0;
    i16 i;
    samples++;
    for (i = 0; i < samples; i++) {
        sum += RandomUpTo(range);
    }
    sum /= samples;
    return sum + lo;
}

i32 RandomPercent(i32 value, i32 lo, i32 hi) {
    i32 scaled = RandomAverage(lo + 100, hi + 100, 0) * value;
    i32 remainder = scaled % 100;
    scaled /= 100;
    if (remainder >= 50) {
        scaled++;
    }
    return scaled;
}

i32 ClampDelta(i16 pos, i16 delta, i16 lo, i16 hi) {
    i32 result = delta;
    i32 upper = hi;
    i32 current = pos;
    i32 lower = lo;
    i32 end = pos + result;
    if (end > upper) {
        result = upper - current;
    } else if (end < lower) {
        result = lower - current;
    }
    return result;
}

u16 CappedIncrease(u16 value, u16 amount, u16 max) {
    u16 room;
    if (max < value) {
        return 0;
    }
    room = max - value;
    if (room >= amount) {
        return amount;
    }
    return room;
}

void AddCapped(u16* value, u16 amount, u16 max) {
    *value += CappedIncrease(*value, amount, max);
}

u16 CappedDecrease(u16 value, u16 amount, u16 min) {
    u16 room;
    if (value < min) {
        return 0;
    }
    room = value - min;
    if (room >= amount) {
        return amount;
    }
    return room;
}

void SubCapped(u16* value, u16 amount, u16 min) {
    *value -= CappedDecrease(*value, amount, min);
}

i32 AddClampInt(i32 a, i32 b, i32 lo, i32 hi) {
    return ClampInt(a + b, lo, hi);
}

i16 AddClampShort(i16 a, i16 b, i16 lo, i16 hi) {
    return ClampToShort(AddClampInt(a, b, lo, hi));
}

i16 Direction4(i16 dx, i16 dy) {
    if (dx < 0) {
        if (dy < 0) {
            return dx - dy < 0 ? VIEW_WEST : VIEW_NORTH;
        }
        return dx + dy < 0 ? VIEW_WEST : VIEW_SOUTH;
    }
    if (dy <= 0) {
        return dx + dy > 0;
    }
    return (dx - dy <= 0) + 1;
}

i16 RelativeDirection(i16 x0, i16 y0, i16 x1, i16 y1, i16 facing) {
    i16 dx = x1 - x0;
    i16 dy = y1 - y0;
    i16 rx;
    i16 ry;
    switch (facing) {
        case VIEW_EAST:
            rx = dy;
            ry = -dx;
            break;
        case VIEW_SOUTH:
            rx = -dx;
            ry = -dy;
            break;
        case VIEW_WEST:
            rx = -dy;
            ry = dx;
            break;
        default:
            rx = dx;
            ry = dy;
            break;
    }
    return Direction4(rx, ry);
}

i16 GridDistance(i16 x0, i16 y0, i16 x1, i16 y1) {
    i16 across = abs(x1 - x0);
    i16 down = abs(y1 - y0);
    if (down > across) {
        return down;
    }
    return across;
}

void SortShortPair(i16* lo, i16* hi) {
    i16 a = *lo;
    i16 b = *hi;
    if (a > b) {
        *lo = b;
        *hi = a;
    }
}

char* FilterTextMarks(const char* text, b16 keepMarks) {
    char* output;
    u16 ch;
    g_filteredText[0] = '\0';
    output = g_filteredText;
    while ((ch = _mbsnextc(text)) != 0) {
        if (ch == 0x8197) {
            if (!keepMarks) {
                break;
            }
        } else {
            AppendTextChar(output, ch);
            output = _mbsinc(output);
        }
        text = _mbsinc(text);
    }
    return g_filteredText;
}

void* ListNext(void* node) {
    ListNode* entry = node;
    if (entry != NULL) {
        return entry->next;
    }
    return NULL;
}

void* ListLast(void* node) {
    ListNode* entry = node;
    while (entry != NULL) {
        ListNode* next = entry->next;
        if (next == NULL) {
            return entry;
        }
        entry = next;
    }
    return NULL;
}

void ListInsertAfter(void* pos, void* node) {
    ListNode* at = pos;
    ListNode* first = node;
    ListNode* last = ListLast(first);
    if (at->next != NULL) {
        at->next->prev = last;
    }
    first->prev = at;
    last->next = at->next;
    at->next = first;
}

void* ListAppend(void* list, void* node) {
    ListNode* head = list;
    ListNode* entry = node;
    ListNode* last = ListLast(head->next);
    if (last != NULL) {
        ListInsertAfter(last, entry);
    } else {
        last = head;
        head->next = entry;
        entry->prev = head;
    }
    return last;
}

void* ListUnlink(void* node) {
    ListNode* entry = node;
    if (entry->prev != NULL) {
        entry->prev->next = entry->next;
    }
    if (entry->next != NULL) {
        entry->next->prev = entry->prev;
    }
    entry->prev = NULL;
    entry->next = NULL;
    return entry;
}

void* ListPopLast(void* node) {
    ListNode* last = ListLast(node);
    if (last != NULL) {
        ListUnlink(last);
    }
    return last;
}

void ClearDrawTable(void) {
    memset(s_drawTable, 0, sizeof(s_drawTable));
}

void MarkDrawCell(i16 index) {
    s_drawTable[(i16)(index / CHAR_BIT)] |= GetMsbBitMask(index);
}

b16 GetPartyView(i16 x, i16 y) {
    MapCoord party = GetMapCoord();
    return IsCellInViewCone(party.x, party.y, x, y);
}

i16 DistanceFromParty(i16 x, i16 y) {
    MapCoord party = GetMapCoord();
    return GridDistance(party.x, party.y, x, y);
}

i16 StepViewCell(i16 col, i16 row, i32 dir, i16 axis) {
    if (axis == VIEW_CELL_COLUMN) {
        switch (dir) {
            case VIEW_EAST:
                col++;
                break;
            case VIEW_WEST:
                col--;
                break;
        }
        return col;
    }
    switch (dir) {
        case VIEW_NORTH:
            row--;
            break;
        case VIEW_SOUTH:
            row++;
            break;
    }
    return row;
}

b32 CanFloodViewCell(i16 col, i16 row, i32 direction) {
    switch (direction & 3) {
        case VIEW_NORTH:
            if (row - 1 >= 0 && s_viewFloodMask[row - 1][col]) {
                return true;
            }
            break;
        case VIEW_EAST:
            if (col + 1 < 7 && s_viewFloodMask[row][col + 1]) {
                return true;
            }
            break;
        case VIEW_SOUTH:
            if (row + 1 < 4 && s_viewFloodMask[row + 1][col]) {
                return true;
            }
            break;
        case VIEW_WEST:
            if (col - 1 >= 0 && s_viewFloodMask[row][col - 1]) {
                return true;
            }
            break;
    }
    return false;
}

void ViewCellToMapCell(i16 x, i16 y, i32 dir, i16* col, i16* row, i16 width, i16 height) {
    *col += -3;
    *row += -3;
    switch (dir) {
        case VIEW_NORTH:
            x += *col;
            y += *row;
            break;
        case VIEW_EAST:
            x -= *row;
            y += *col;
            break;
        case VIEW_SOUTH:
            x -= *col;
            y -= *row;
            break;
        case VIEW_WEST:
            x += *row;
            y -= *col;
            break;
    }
    *col = x;
    *row = y;
    if (*col < 0 || *col >= width) {
        *col = MAP_COORD_NONE;
    }
    if (*row < 0 || *row >= height) {
        *row = MAP_COORD_NONE;
    }
}

i32 GetWallAt(i16 x, i16 y, i32 side, i16 width, i16 height) {
    i32 wall = GetWallCode(x, y, side, width, height);
    if (wall == WALL_KIND_INVISIBLE_BARRIER) {
        wall = WALL_KIND_NONE;
    }
    return wall;
}

i32 ViewCellHasWall(i16 x, i16 y, i32 dir, i16 col, i16 row, i32 side, i16 width, i16 height) {
    ViewCellToMapCell(x, y, dir, &col, &row, width, height);
    if (col == MAP_COORD_NONE || row == MAP_COORD_NONE) {
        return 1;
    }
    return GetWallAt(col, row, side, width, height);
}

void FloodViewCells(
    i16 x,
    i16 y,
    i32 dir,
    i16 col,
    i16 row,
    i16 previousStep,
    i16 blockedStep,
    i16 width,
    i16 height
) {
    i32 side;
    if (x < 0) {
        x += width;
    } else if (x >= width) {
        x -= width;
    }
    if (y < 0) {
        y += height;
    } else if (y >= height) {
        y -= height;
    }
    if (row < 0 || row >= 4 || col < 0 || col >= 7) {
        return;
    }
    g_viewCells[row][col] = 1;
    side = (dir - 1) & 3;
    if (!GetWallAt(x, y, side, width, height) && CanFloodViewCell(col, row, VIEW_WEST)
        && previousStep != VIEW_EAST && blockedStep != VIEW_WEST) {
        FloodViewCells(
            StepViewCell(x, y, side, 0),
            StepViewCell(x, y, side, 1),
            dir,
            col - 1,
            row,
            VIEW_WEST,
            VIEW_EAST,
            width,
            height
        );
    }
    if (!GetWallAt(x, y, dir & 3, width, height) && CanFloodViewCell(col, row, VIEW_NORTH)) {
        FloodViewCells(
            StepViewCell(x, y, dir, VIEW_CELL_COLUMN),
            StepViewCell(x, y, dir, VIEW_CELL_ROW),
            dir,
            col,
            row - 1,
            VIEW_NORTH,
            blockedStep,
            width,
            height
        );
    }
    side = (dir + 1) & 3;
    if (!GetWallAt(x, y, side, width, height) && CanFloodViewCell(col, row, VIEW_EAST)
        && previousStep != VIEW_WEST && blockedStep != VIEW_EAST) {
        FloodViewCells(
            StepViewCell(x, y, side, 0),
            StepViewCell(x, y, side, 1),
            dir,
            col + 1,
            row,
            VIEW_EAST,
            VIEW_WEST,
            width,
            height
        );
    }
}

static __inline void HideLeftViewEdge(int k) {
    if (k == 1) {
        g_viewCells[0][0] = 0;
    }
    if (k == 2) {
        g_viewCells[0][1] = 0;
    }
    if (k == 8) {
        g_viewCells[1][1] = 0;
        g_viewCells[0][0] = 0;
    }
    if (k == 13) {
        g_viewCells[2][2] = 0;
        g_viewCells[1][1] = 0;
        g_viewCells[0][1] = 0;
        g_viewCells[0][0] = 0;
    }
}

static __inline void HideLeftViewWedge(int k) {
    if (k == 1) {
        g_viewCells[0][0] = 0;
    }
    if (k == 2) {
        g_viewCells[0][1] = 0;
    }
    if (k == 8) {
        g_viewCells[1][1] = 0;
        g_viewCells[0][1] = 0;
        g_viewCells[0][0] = 0;
    }
    if (k == 13) {
        g_viewCells[2][2] = 0;
        g_viewCells[1][2] = 0;
        g_viewCells[1][1] = 0;
        g_viewCells[0][2] = 0;
        g_viewCells[0][1] = 0;
        g_viewCells[0][0] = 0;
    }
}

static __inline void HideRightViewEdge(int k) {
    if (k == 7) {
        g_viewCells[0][6] = 0;
    }
    if (k == 6) {
        g_viewCells[0][5] = 0;
    }
    if (k == 12) {
        g_viewCells[1][5] = 0;
        g_viewCells[0][6] = 0;
    }
    if (k == 15) {
        g_viewCells[2][4] = 0;
        g_viewCells[1][5] = 0;
        g_viewCells[0][5] = 0;
        g_viewCells[0][6] = 0;
    }
}

static __inline void HideRightViewWedge(int k) {
    if (k == 7) {
        g_viewCells[0][6] = 0;
    }
    if (k == 6) {
        g_viewCells[0][5] = 0;
    }
    if (k == 12) {
        g_viewCells[1][5] = 0;
        g_viewCells[0][5] = 0;
        g_viewCells[0][6] = 0;
    }
    if (k == 15) {
        g_viewCells[2][4] = 0;
        g_viewCells[1][4] = 0;
        g_viewCells[1][5] = 0;
        g_viewCells[0][4] = 0;
        g_viewCells[0][5] = 0;
        g_viewCells[0][6] = 0;
    }
}

void UpdateViewCells(i16 x, i16 y) {
    int dir;
    i16 width;
    i16 height;
    i16 col;
    i16 row;
    int side;
    int k;

    memset(g_viewCells, 0, sizeof(g_viewCells));
    dir = GetViewDirection();
    GetMapSize(&width, &height);
    s_viewFloodMask[3][4] = 1;
    s_viewFloodMask[3][2] = 1;
    FloodViewCells(x, y, dir, 3, 3, 0, 0, width, height);
    s_viewFloodMask[3][4] = 0;
    s_viewFloodMask[3][2] = 0;
    g_viewCells[3][4] = 0;
    g_viewCells[3][2] = 0;
    for (k = 1; k < 17; k++) {
        col = s_viewCellOrder[k - 1].col;
        row = s_viewCellOrder[k - 1].row;
        switch (k) {
            case 1:
            case 2:
            case 8:
            case 13:
                side = (dir - 1) & 3;
                if (ViewCellHasWall(x, y, dir, col + 1, row, side, width, height)
                    && ViewCellHasWall(x, y, dir, col, row + 1, dir, width, height)) {
                    HideLeftViewEdge(k);
                }
                if (ViewCellHasWall(x, y, dir, col + 1, row, side, width, height)
                    && ViewCellHasWall(x, y, dir, col + 1, row + 1, side, width, height)) {
                    HideLeftViewEdge(k);
                }
                if (ViewCellHasWall(x, y, dir, col + 1, ++row, side, width, height)
                    && ViewCellHasWall(x, y, dir, col + 1, row, dir, width, height)) {
                    HideLeftViewWedge(k);
                }
                if (ViewCellHasWall(x, y, dir, col, row, dir, width, height)
                    && ViewCellHasWall(x, y, dir, col + 1, row, dir, width, height)) {
                    HideLeftViewWedge(k);
                }
                break;
            case 3:
            case 9:
                if ((ViewCellHasWall(x, y, dir, col + 1, row, (dir - 1) & 3, width, height)
                     && ViewCellHasWall(x, y, dir, col, row + 1, dir, width, height))
                    || (ViewCellHasWall(x, y, dir, col, ++row, dir, width, height)
                        && ViewCellHasWall(x, y, dir, col + 1, row, dir, width, height))) {
                    if (k == 3) {
                        g_viewCells[0][2] = 0;
                    }
                    if (k == 9) {
                        g_viewCells[1][2] = 0;
                        g_viewCells[0][1] = 0;
                    }
                }
                break;
            case 6:
            case 7:
            case 12:
            case 15:
                side = (dir + 1) & 3;
                if (ViewCellHasWall(x, y, dir, col - 1, row, side, width, height)
                    && ViewCellHasWall(x, y, dir, col, row + 1, dir, width, height)) {
                    HideRightViewEdge(k);
                }
                if (ViewCellHasWall(x, y, dir, col - 1, row, side, width, height)
                    && ViewCellHasWall(x, y, dir, col - 1, row + 1, side, width, height)) {
                    HideRightViewEdge(k);
                }
                if (ViewCellHasWall(x, y, dir, col - 1, ++row, side, width, height)
                    && ViewCellHasWall(x, y, dir, col - 1, row, dir, width, height)) {
                    HideRightViewWedge(k);
                }
                if (ViewCellHasWall(x, y, dir, col, row, dir, width, height)
                    && ViewCellHasWall(x, y, dir, col - 1, row, dir, width, height)) {
                    HideRightViewWedge(k);
                }
                break;
            case 5:
            case 11:
                if ((ViewCellHasWall(x, y, dir, col - 1, row, (dir + 1) & 3, width, height)
                     && ViewCellHasWall(x, y, dir, col, row + 1, dir, width, height))
                    || (ViewCellHasWall(x, y, dir, col, ++row, dir, width, height)
                        && ViewCellHasWall(x, y, dir, col - 1, row, dir, width, height))) {
                    if (k == 5) {
                        g_viewCells[0][4] = 0;
                    }
                    if (k == 11) {
                        g_viewCells[1][4] = 0;
                        g_viewCells[0][5] = 0;
                    }
                }
                break;
            case 4:
            case 10:
            case 14:
                if (ViewCellHasWall(x, y, dir, col, ++row, dir, width, height)) {
                    if (k == 4) {
                        g_viewCells[0][3] = 0;
                    }
                    if (k == 10) {
                        g_viewCells[1][3] = 0;
                        g_viewCells[0][3] = 0;
                    }
                    if (k == 14) {
                        g_viewCells[2][3] = 0;
                        g_viewCells[1][3] = 0;
                        g_viewCells[0][3] = 0;
                    }
                }
                break;
            case 16:
                if (GetWallAt(x, y, dir, width, height)) {
                    g_viewCells[0][4] = 0;
                    g_viewCells[0][3] = 0;
                    g_viewCells[0][2] = 0;
                    g_viewCells[2][3] = 0;
                    g_viewCells[1][3] = 0;
                }
                break;
        }
    }
}

static const u8 s_wallStops[16][2] = {
    {0, 0},
    {1, 1},
    {1, 2},
    {3, 3},
    {3, 3},
    {3, 3},
    {0, 3},
    {3, 3},
    {3, 3},
    {3, 3},
    {3, 3},
    {1, 2},
    {3, 0},
    {3, 3},
    {3, 3},
    {3, 3},
};

static i16 s_sideWeights[4] = {27, 9, 3, 1};

b16 IsCellInViewCone(i16 x, i16 y, i16 cellX, i16 cellY) {
    i16 row;
    i16 col;
    switch (GetViewDirection()) {
        case VIEW_NORTH:
            row = cellY - y + 3;
            col = cellX - x + 3;
            break;
        case VIEW_EAST:
            row = x - cellX + 3;
            col = cellY - y + 3;
            break;
        case VIEW_SOUTH:
            row = y - cellY + 3;
            col = x - cellX + 3;
            break;
        case VIEW_WEST:
            row = cellX - x + 3;
            col = y - cellY + 3;
            break;
    }
    if (row > 3) {
        return false;
    }
    return g_viewCells[row][col] != 0;
}

MapCoord GetLayerOrigin(i16 layer) {
    MapCoord origin;
    i16 cell = layer / 2;
    origin.x = cell % WORLD_BLOCK_COLUMNS;
    origin.y = cell / WORLD_BLOCK_COLUMNS;
    origin.x *= WORLD_BLOCK_WIDTH;
    origin.y *= WORLD_BLOCK_HEIGHT;
    return origin;
}

MapCoord GetWorldBlockOffset(i16 x, i16 y) {
    MapCoord offset;
    offset.x = x % WORLD_BLOCK_WIDTH;
    offset.y = y % WORLD_BLOCK_HEIGHT;
    return offset;
}

i16 GetWorldMapBlock(i16 x, i16 y) {
    i16 row = y / WORLD_BLOCK_HEIGHT;
    return x / WORLD_BLOCK_WIDTH + row * WORLD_BLOCK_COLUMNS;
}

i16 GetWorldBlockX(i16 x) {
    return x % WORLD_BLOCK_WIDTH;
}

i16 GetWorldBlockY(i16 y) {
    return y % WORLD_BLOCK_HEIGHT;
}

#define IsPointInWorldView(x, y) ((x) >= 0 && (x) < SCREEN_WIDTH && (y) >= 0 && (y) < VIEW_HEIGHT)

MapCoord GetWorldCellAt(i16 x, i16 y) {
    MapCoord cell;
    cell.y = MAP_COORD_NONE;
    cell.x = MAP_COORD_NONE;
    if (IsPointInWorldView(x, y)) {
        cell = GetWorldViewOrigin();
        cell.x += x;
        cell.y += y;
    }
    return cell;
}

MapCoord GetMouseWorldCell(void) {
    const i16 blockIndex = GetWorldBlock();
    MapCoord cell;
    cell.y = MAP_COORD_NONE;
    cell.x = MAP_COORD_NONE;
    if (!IsPointInWorldView(g_mousePosition.x, g_mousePosition.y)) {
        return cell;
    }
    cell.x = g_mousePosition.x + 0x70;
    cell.y = g_mousePosition.y + 0x24;
    cell.x += blockIndex % WORLD_BLOCK_COLUMNS * WORLD_BLOCK_WIDTH;
    cell.y += blockIndex / WORLD_BLOCK_COLUMNS * WORLD_BLOCK_HEIGHT;
    return cell;
}

b16 IsWorldCellInMap(i16 x, i16 y) {
    if (x >= 0 && x < WORLD_BLOCK_COLUMNS * WORLD_BLOCK_WIDTH && y >= 0
        && y < WORLD_BLOCK_ROWS * WORLD_BLOCK_HEIGHT) {
        return true;
    }
    return false;
}

i16 TurnDirection(i16 direction, i16 turn) {
    return (u8)(direction + turn) & 3;
}

MapCoord MoveMapCoord(MapCoord pos, i16 direction, i16 across, i16 along) {
    ApplyFacingOffset(&pos.x, &pos.y, direction, across, along);
    WrapMapPosition(&pos.x, &pos.y);
    return pos;
}

MapCoord OffsetCoordClamped(MapCoord pos, i16 direction, i16 across, i16 along) {
    ApplyFacingOffset(&pos.x, &pos.y, direction, across, along);
    ClampMapPosition(&pos.x, &pos.y);
    return pos;
}

void OffsetMapCoord(i16* x, i16* y, i16 dir, i16 across, i16 along) {
    MapCoord pos;
    pos.x = *x;
    pos.y = *y;
    pos = MoveMapCoord(pos, dir, across, along);
    *x = pos.x;
    *y = pos.y;
}

i16 GetWallAtOffset(i16 x, i16 y, i16 dir, i16 across, i16 along) {
    MapCoord pos;
    pos.x = x;
    pos.y = y;
    pos = MoveMapCoord(pos, dir, across, along);
    return RevealAreaMapAt(pos.x, pos.y);
}

void StepMapCoordBy(i16* x, i16* y, i16 direction, i16 across, i16 along) {
    MapCoord pos;
    pos.x = *x;
    pos.y = *y;
    pos = OffsetCoordClamped(pos, direction, across, along);
    *x = pos.x;
    *y = pos.y;
}

i16 GetWallAtOffsetClamped(i16 x, i16 y, i16 dir, i16 across, i16 along) {
    MapCoord pos;
    pos.x = x;
    pos.y = y;
    pos = OffsetCoordClamped(pos, dir, across, along);
    return RevealAreaMapAt(pos.x, pos.y);
}

i16 GetCellWall(i16 direction, i16 turn, u16 cell) {
    switch (TurnDirection(direction, turn)) {
        case VIEW_NORTH:
            return cell & 0xf;
        case VIEW_EAST:
            return cell >> 4 & 0xf;
        case VIEW_SOUTH:
            return cell >> 8 & 0xf;
        case VIEW_WEST:
            return cell >> 12;
    }
    return 0;
}

u16 GetRotatedWallAtOffset(i16 x, i16 y, i16 dir, i16 across, i16 along) {
    return RotateByDirection(GetWallAtOffset(x, y, dir, across, along), dir);
}

i16 GetMapWallKind(i16 x, i16 y, i16 direction) {
    return GetCellWall(direction, 0, RevealAreaMapAt(x, y));
}

i16 StepMapCoord(i16* x, i16* y, i16 dir, i16 turn) {
    i16 facing = TurnDirection(dir, turn);
    OffsetMapCoord(x, y, facing, 0, -1);
    WrapMapPosition(x, y);
    return facing;
}

u8 WallStops(i16 wall, i16 mode) {
    return s_wallStops[(u8)wall & 0xf][mode];
}

i16 GetCellWallStop(i16 direction, i16 turn, u16 cell) {
    i16 wall = GetCellWall(direction, turn, cell);
    return WallStops(wall, WALL_STOP_GEOMETRY);
}

i16 GetWallStopCode(u16 cell, i16 mode) {
    i16 code = 0;
    i16 i;
    i16 stop;
    for (i = 0; i < 4; i++) {
        cell = RotateByDirection(cell, 3);
        stop = WallStops(cell, mode);
        if (stop == 2) {
            stop = true;
        }
        if (stop == WALL_STOP_SOLID) {
            stop = 2;
        }
        code += stop * s_sideWeights[i];
    }
    return code;
}

i16 GetFacingBit(void) {
    i16 bit = 1;
    bit <<= g_party.field.pos.direction;
    return bit;
}

MapCoord RelativeOffset(i16 x0, i16 y0, i16 direction, i16 x1, i16 y1) {
    i16 dx = x1 - x0;
    i16 dy = y1 - y0;
    MapCoord offset;
    switch (direction & 3) {
        case VIEW_EAST:
            offset.x = dy;
            offset.y = -dx;
            break;
        case VIEW_SOUTH:
            offset.x = -dx;
            offset.y = -dy;
            break;
        case VIEW_WEST:
            offset.x = -dy;
            offset.y = dx;
            break;
        default:
            offset.x = dx;
            offset.y = dy;
            break;
    }
    return offset;
}

void OffsetMapCoordFacing(i16* x, i16* y, i16 direction, i16 across, i16 along) {
    ApplyFacingOffset(x, y, direction, across, along);
}

i16 WallStopsToward(i16 x, i16 y, i16 direction, i16 turn) {
    i16 wall = GetCellWall(direction, turn, RevealAreaMapAt(x, y));
    return WallStops(wall, WALL_STOP_MOVEMENT);
}
