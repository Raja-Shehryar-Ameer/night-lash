// ============================================================================
//  physics.h  -  axis-separated AABB movement against the tile grid
// ============================================================================
#ifndef NL_PHYSICS_H
#define NL_PHYSICS_H
#include "level.h"

enum MoveFlags { MV_WALL = 1, MV_LAND = 2, MV_CEIL = 4, MV_LIFT = 8 };

bool solidOverlap(char** lvl, int cols, float x, float y, float w, float h)
{
    int c0 = floorDiv(x + 0.5f, CELL), c1 = floorDiv(x + w - 0.5f, CELL);
    int r0 = floorDiv(y + 0.5f, CELL), r1 = floorDiv(y + h - 0.5f, CELL);
    for (int r = r0; r <= r1; r++)
        for (int c = c0; c <= c1; c++)
            if (solidAt(lvl, cols, r, c)) return true;
    return false;
}

// Moves a box by (dx, dy), resolving collisions. Returns MoveFlags.
// liftIdx receives the lift landed on (or -1).
int moveBox(char** lvl, int cols, float& x, float& y, float w, float h, float dx, float dy,
            bool dropThrough, bool ladderTops, float lf[][LF_COUNT], int lfi[][LI_COUNT], int nLift,
            int& liftIdx)
{
    int flags = 0;
    liftIdx = -1;
    // ------------------------------------------------------------ X axis
    if (dx != 0)
    {
        float nx = x + dx;
        // exact row span (a 1 px tolerance here let bodies slip sideways into ledges)
        int r0 = floorDiv(y + 0.01f, CELL), r1 = floorDiv(y + h - 0.01f, CELL);
        if (dx > 0)
        {
            int oldC = floorDiv(x + w - 0.001f, CELL), newC = floorDiv(nx + w - 0.001f, CELL);
            for (int c = oldC + 1; c <= newC && !(flags & MV_WALL); c++)
                for (int r = r0; r <= r1; r++)
                    if (solidAt(lvl, cols, r, c)) { nx = c * CELL - w; flags |= MV_WALL; break; }
        }
        else
        {
            int oldC = floorDiv(x, CELL), newC = floorDiv(nx, CELL);
            for (int c = oldC - 1; c >= newC && !(flags & MV_WALL); c--)
                for (int r = r0; r <= r1; r++)
                    if (solidAt(lvl, cols, r, c)) { nx = (c + 1) * CELL; flags |= MV_WALL; break; }
        }
        x = nx;
    }
    // ------------------------------------------------------------ Y axis
    if (dy != 0)
    {
        int c0 = floorDiv(x + 0.01f, CELL), c1 = floorDiv(x + w - 0.01f, CELL);
        if (dy > 0)
        {
            float bOld = y + h, bNew = y + h + dy;
            float landY = 1e9f;
            int rA = floorDiv(bOld - 0.001f, CELL), rB = floorDiv(bNew - 0.001f, CELL);
            for (int r = rA + 1; r <= rB && landY > 1e8f; r++)
                for (int c = c0; c <= c1; c++)
                {
                    if (solidAt(lvl, cols, r, c) || (!dropThrough && oneWayAt(lvl, cols, r, c, ladderTops)))
                    {
                        landY = (float)(r * CELL);
                        break;
                    }
                }
            int liftHit = -1;
            if (!dropThrough)
            {
                for (int i = 0; i < nLift; i++)
                {
                    if (!lfi[i][LI_ON]) continue;
                    float lx = lf[i][L_X], ly = lf[i][L_Y];
                    // feet at or above the lift top before this move (a rider was already carried by L_DY)
                    if (x + w > lx + 4 && x < lx + LIFT_W - 4 && bOld <= fmaxf(ly, ly - lf[i][L_DY]) + 2.0f &&
                        bNew >= ly && ly < landY)
                    {
                        landY = ly;
                        liftHit = i;
                    }
                }
            }
            if (landY < 1e8f)
            {
                y = landY - h;
                flags |= MV_LAND;
                if (liftHit >= 0) { flags |= MV_LIFT; liftIdx = liftHit; }
            }
            else y += dy;
        }
        else
        {
            float nTop = y + dy;
            int rA = floorDiv(y, CELL), rB = floorDiv(nTop, CELL);
            bool hit = false;
            for (int r = rA - 1; r >= rB && !hit; r--)
                for (int c = c0; c <= c1; c++)
                    if (solidAt(lvl, cols, r, c)) { y = (float)((r + 1) * CELL); hit = true; flags |= MV_CEIL; break; }
            if (!hit) y = nTop;
        }
    }
    return flags;
}

// Is the box resting on something? returns 0 none, 1 terrain, 2 lift (liftIdx set)
int groundCheck(char** lvl, int cols, float x, float y, float w, float h, bool dropThrough,
                bool ladderTops, float lf[][LF_COUNT], int lfi[][LI_COUNT], int nLift, int& liftIdx)
{
    liftIdx = -1;
    float feet = y + h;
    for (int i = 0; i < nLift; i++)
    {
        if (!lfi[i][LI_ON]) continue;
        if (fabs(feet - lf[i][L_Y]) < 1.5f && x + w > lf[i][L_X] + 4 && x < lf[i][L_X] + LIFT_W - 4 && !dropThrough)
        {
            liftIdx = i;
            return 2;
        }
    }
    int r = (int)floor(feet / CELL + 0.5f);
    if (fabs(feet - r * CELL) > 0.6f) return 0;
    int c0 = floorDiv(x + 1.0f, CELL), c1 = floorDiv(x + w - 1.0f, CELL);
    for (int c = c0; c <= c1; c++)
        if (solidAt(lvl, cols, r, c) || (!dropThrough && oneWayAt(lvl, cols, r, c, ladderTops))) return 1;
    return 0;
}

// The tile char directly under the centre of the feet (for belts / crumble triggers)
char tileUnderFeet(char** lvl, int cols, float x, float y, float w, float h, float fx)
{
    int r = (int)floor((y + h) / CELL + 0.5f);
    int c = floorDiv(x + w * fx, CELL);
    return cellAt(lvl, cols, r, c);
}

// Lifts move first each frame; they remember their displacement for riders.
void updateLifts(float lf[][LF_COUNT], int lfi[][LI_COUNT], int nLift, float ts)
{
    for (int i = 0; i < nLift; i++)
    {
        if (!lfi[i][LI_ON] || lfi[i][LI_AXIS] == 2) continue;     // axis 2: moved by its level object
        float v = lf[i][L_V] * ts;
        if (lfi[i][LI_AXIS] == 0)
        {
            float ox = lf[i][L_X];
            lf[i][L_X] += v;
            if (lf[i][L_X] > lf[i][L_MAX]) { lf[i][L_X] = lf[i][L_MAX]; lf[i][L_V] = -fabs(lf[i][L_V]); }
            if (lf[i][L_X] < lf[i][L_MIN]) { lf[i][L_X] = lf[i][L_MIN]; lf[i][L_V] = fabs(lf[i][L_V]); }
            lf[i][L_DX] = lf[i][L_X] - ox;
            lf[i][L_DY] = 0;
        }
        else
        {
            float oy = lf[i][L_Y];
            lf[i][L_Y] += v;
            if (lf[i][L_Y] > lf[i][L_MAX]) { lf[i][L_Y] = lf[i][L_MAX]; lf[i][L_V] = -fabs(lf[i][L_V]); }
            if (lf[i][L_Y] < lf[i][L_MIN]) { lf[i][L_Y] = lf[i][L_MIN]; lf[i][L_V] = fabs(lf[i][L_V]); }
            lf[i][L_DY] = lf[i][L_Y] - oy;
            lf[i][L_DX] = 0;
        }
    }
}

#endif
